// SPDX-License-Identifier: GPL-3.0-or-later
#include "calc.h"
#include "units.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

namespace
{
constexpr int LiveTimeout = 400;
constexpr int FinalTimeout = 3000;
constexpr int HistorySize = 200;
constexpr int LongestText = 2000;
const QString Minus(QChar(0x2212));

QString historyFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/history.json");
}

bool isOperator(QChar c)
{
    return QStringLiteral("+−×÷^").contains(c);
}

bool endsOperand(const QString &text)
{
    if (text.isEmpty())
        return false;
    const QChar last = text.back();
    return last.isLetterOrNumber() || QStringLiteral(")!%πe²³°¹").contains(last);
}
}

Calc::Calc(QObject *parent)
    : QObject(parent)
{
    m_worker.moveToThread(&m_thread);
    m_thread.start();
    QMetaObject::invokeMethod(&m_worker, [this] {
        m_engine = std::make_unique<Engine>();
        const QDateTime rates = m_engine->ratesTime();
        QMetaObject::invokeMethod(this, [this, rates] {
            m_rates = rates;
            Q_EMIT ratesChanged();
        });
    });

    const auto oneOf = [this](const char *key, const QStringList &values) {
        const QString value = m_settings.value(QLatin1String(key)).toString();
        return values.contains(value) ? value : values.first();
    };
    m_mode = oneOf("mode", {QStringLiteral("basic"), QStringLiteral("scientific"), QStringLiteral("programmer"), QStringLiteral("converter")});
    m_separators = oneOf("separators", {QStringLiteral("auto"), QStringLiteral("comma"), QStringLiteral("point")});
    m_angle = oneOf("angle", {QStringLiteral("deg"), QStringLiteral("rad"), QStringLiteral("grad")});
    m_base = oneOf("base", {QStringLiteral("10"), QStringLiteral("16"), QStringLiteral("8"), QStringLiteral("2")}).toInt();
    m_word.bits = oneOf("bits", {QStringLiteral("64"), QStringLiteral("32"), QStringLiteral("16"), QStringLiteral("8")}).toInt();
    m_word.isSigned = m_settings.value(QStringLiteral("signed"), true).toBool();
    m_historyOpen = m_settings.value(QStringLiteral("historyOpen"), false).toBool();
    m_format = Text::Format::named(m_separators);
    m_category = qBound(0, m_settings.value(QStringLiteral("category"), 1).toInt(), int(unitCategories().size()) - 1);
    loadUnits();

    QFile file(historyFile());
    if (file.open(QIODevice::ReadOnly))
        m_history = QJsonDocument::fromJson(file.readAll()).array().toVariantList();
    refresh();
}

Calc::~Calc()
{
    if (m_download)
        m_download->wait();
    m_latest = -1;
    QMetaObject::invokeMethod(&m_worker, [this] { m_engine.reset(); }, Qt::BlockingQueuedConnection);
    m_thread.quit();
    m_thread.wait();
}

template<typename F>
auto Calc::ask(F work)
{
    ++m_latest; // drops what is waiting, so this one is next
    decltype(work(*m_engine)) result;
    QMetaObject::invokeMethod(&m_worker, [&] { result = work(*m_engine); }, Qt::BlockingQueuedConnection);
    return result;
}

// --- settings

void Calc::setMode(const QString &mode)
{
    if (mode == m_mode)
        return;
    const bool wasProgrammer = programmer();
    m_mode = mode;
    m_settings.setValue(QStringLiteral("mode"), mode);
    // Expressions with bitwise operators mean nothing elsewhere, and the other way around.
    if (wasProgrammer || programmer()) {
        const QString digits = ungrouped(m_text);
        static const QRegularExpression number(QStringLiteral("^\\d{1,18}$"));
        m_undo.clear();
        m_previous.clear();
        m_shown.clear();
        m_finished = false;
        const bool keep = (!wasProgrammer || m_base == 10) && number.match(digits).hasMatch();
        change(keep ? (programmer() ? Programmer::format(digits.toULongLong(), m_base, {}) : digits) : QString(), LongestText, false);
    }
    Q_EMIT modeChanged();
    refresh();
}

void Calc::setSeparators(const QString &choice)
{
    if (choice == m_separators)
        return;
    const Text::Format old = m_format;
    m_separators = choice;
    m_settings.setValue(QStringLiteral("separators"), choice);
    m_format = Text::Format::named(choice);
    // history and results were written with the old ones
    const auto translate = [&](const QString &text) {
        QString out = Text::ungroup(text, old);
        out.replace(old.point, m_format.point);
        return Text::group(out, m_format);
    };
    for (QVariant &entry : m_history) {
        QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("base")).toInt() == 0) {
            map[QStringLiteral("text")] = translate(map.value(QStringLiteral("text")).toString());
            map[QStringLiteral("result")] = translate(map.value(QStringLiteral("result")).toString());
        }
        entry = map;
    }
    saveHistory();
    m_undo.clear();
    if (programmer()) {
        m_text = Programmer::group(m_text.remove(old.group), m_base, m_format.group);
    } else {
        m_text = translate(m_text);
        m_shown = translate(m_shown);
        m_previous = translate(m_previous);
        if (!m_memory.isEmpty())
            m_memory = translate(m_memory);
    }
    m_cursor = m_text.size();
    Q_EMIT separatorsChanged();
    Q_EMIT historyChanged();
    Q_EMIT memoryChanged();
    Q_EMIT textChanged();
    refresh();
}

void Calc::setAngle(const QString &angle)
{
    if (angle == m_angle)
        return;
    m_angle = angle;
    m_settings.setValue(QStringLiteral("angle"), angle);
    Q_EMIT angleChanged();
    refresh();
}

void Calc::setHistoryOpen(bool open)
{
    if (open == m_historyOpen)
        return;
    m_historyOpen = open;
    m_settings.setValue(QStringLiteral("historyOpen"), open);
    Q_EMIT historyOpenChanged();
}

Engine::Angle Calc::engineAngle() const
{
    return m_angle == QLatin1String("deg") ? Engine::Angle::Degrees : m_angle == QLatin1String("rad") ? Engine::Angle::Radians : Engine::Angle::Gradians;
}

// --- editing

QString Calc::grouped(const QString &text) const
{
    return programmer() ? Programmer::group(text, m_base, m_format.group) : Text::group(text, m_format);
}

QString Calc::ungrouped(const QString &text) const
{
    return programmer() ? Programmer::ungroup(text, m_format.group) : Text::ungroup(text, m_format);
}

void Calc::change(const QString &plain, int cursor, bool remember)
{
    if (plain.size() > LongestText)
        return;
    if (remember) {
        m_undo.append({m_text, m_previous, m_shown, m_cursor, m_finished});
        if (m_undo.size() > 200)
            m_undo.removeFirst();
    }
    if (plain.isEmpty())
        m_shown.clear();
    m_text = grouped(plain);
    // the cursor goes after the same character as before, wherever the separators are now
    int at = 0;
    for (int seen = 0; at < m_text.size() && seen < cursor; ++at)
        if (!ungrouped(m_text.mid(at, 1)).isEmpty())
            ++seen;
    m_cursor = m_start = m_end = at;
    Q_EMIT textChanged();
    refresh();
}

void Calc::select(int start, int end)
{
    m_start = qBound(0, qMin(start, end), int(m_text.size()));
    m_end = qBound(0, qMax(start, end), int(m_text.size()));
}

void Calc::replaceSelection(const QString &token)
{
    const QString before = ungrouped(m_text.left(m_start));
    change(before + token + ungrouped(m_text.mid(m_end)), before.size() + token.size());
}

void Calc::insert(const QString &pressed)
{
    QString token = pressed;
    if (m_finished) {
        static const QRegularExpression continues(QStringLiteral("^([+−×÷^!%²³⁻ =]|<<|>>)"));
        static const QRegularExpression power(QStringLiteral("^[\\^!²³⁻]"));
        const QString result = ungrouped(m_text);
        const bool whole = m_start == m_end;
        if (whole && continues.match(token).hasMatch()) {
            // −8² would be −64
            const bool wrap = power.match(token).hasMatch() && !QRegularExpression(QStringLiteral("^[\\d%1]+$").arg(QRegularExpression::escape(m_format.point))).match(result).hasMatch();
            m_undo.append({m_text, m_previous, m_shown, m_cursor, m_finished});
            m_finished = false;
            m_previous.clear();
            const QString plain = wrap ? QLatin1Char('(') + result + QLatin1Char(')') : result;
            change(plain + token, plain.size() + token.size(), false);
            return;
        }
        m_undo.append({m_text, m_previous, m_shown, m_cursor, m_finished});
        m_finished = false;
        m_previous.clear();
        if (whole && token.size() > 1 && token.endsWith(QLatin1Char('('))) { // √ of the result
            change(token + result, token.size() + result.size(), false);
            return;
        }
        if (whole) {
            m_shown.clear();
            m_text.clear();
            m_start = m_end = 0;
        }
    }

    const QString before = ungrouped(m_text.left(m_start));
    if (!programmer()) {
        if (token == m_format.point) {
            static const QRegularExpression number(QStringLiteral("[\\d.,٫]*$"));
            const QString current = number.match(before).captured();
            if (current.contains(m_format.point))
                return;
            if (current.isEmpty())
                token.prepend(QLatin1Char('0'));
        } else if (token.size() == 1 && isOperator(token[0]) && !before.isEmpty() && m_start == m_end) {
            // a second operator replaces the first, but 2 × −3 is fine
            const QChar last = before.back();
            const bool negative = token == Minus && QStringLiteral("×÷^").contains(last);
            if (isOperator(last) && !negative) {
                int from = before.size() - 1;
                while (from > 0 && isOperator(before[from - 1]))
                    --from;
                if (from > 0 || token == Minus)
                    change(before.left(from) + token + ungrouped(m_text.mid(m_end)), from + token.size());
                return;
            }
        }
        if (token.size() == 1 && before.isEmpty() && QStringLiteral("+×÷^!%").contains(token))
            return; // nothing to work on
    }
    replaceSelection(token);
}

bool Calc::type(int key, const QString &typedText)
{
    switch (key) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        Q_EMIT typed(QStringLiteral("="));
        equals();
        return true;
    case Qt::Key_Escape:
        Q_EMIT typed(QStringLiteral("AC"));
        clear();
        return true;
    case Qt::Key_Backspace:
        Q_EMIT typed(QStringLiteral("⌫"));
        backspace();
        return true;
    case Qt::Key_Delete:
        backspace(true);
        return true;
    default:
        break;
    }
    if (typedText.size() != 1 || !typedText[0].isPrint())
        return false;
    const QChar c = typedText[0];
    QString token = c;
    if (c == QLatin1Char('*'))
        token = QStringLiteral("×");
    else if (c == QLatin1Char('/'))
        token = QStringLiteral("÷");
    else if (c == QLatin1Char('-'))
        token = Minus;

    if (programmer()) {
        static const QHash<QChar, QString> words{{QLatin1Char('&'), QStringLiteral(" AND ")}, {QLatin1Char('|'), QStringLiteral(" OR ")}, {QLatin1Char('^'), QStringLiteral(" XOR ")},
                                                {QLatin1Char('~'), QStringLiteral("NOT ")}, {QLatin1Char('<'), QStringLiteral(" << ")}, {QLatin1Char('>'), QStringLiteral(" >> ")},
                                                {QLatin1Char('%'), QStringLiteral(" MOD ")}};
        if (c == QLatin1Char('=')) {
            Q_EMIT typed(QStringLiteral("="));
            equals();
            return true;
        }
        token = words.value(c, token.toUpper());
        bool digit = false;
        const int value = QString(c).toInt(&digit, 16);
        if (digit ? value >= m_base : !words.contains(c) && !QStringLiteral("+−×÷()").contains(token))
            return true; // not in this base
    } else if (c == QLatin1Char('=')) {
        if (!Text::hasUnknown(m_text) || m_text.contains(c)) {
            Q_EMIT typed(token);
            equals();
            return true;
        }
    } else if (c == QLatin1Char('.') || c == QLatin1Char(',')) {
        const bool argument = c == QLatin1Char(',') && !m_finished && Text::wantsArguments(ungrouped(m_text.left(m_start)));
        // where 1,5 is a number, arguments are separated by ;
        token = argument && m_format.point != QLatin1String(",") ? QStringLiteral(";") : m_format.point;
    }
    Q_EMIT typed(token);
    insert(token);
    return true;
}

void Calc::edited(const QString &text, int cursor)
{
    if (text == m_text)
        return;
    m_finished = false;
    m_previous.clear();
    QString before = ungrouped(text.left(cursor)), after = ungrouped(text.mid(cursor));
    for (QString *part : {&before, &after}) {
        part->remove(QRegularExpression(QStringLiteral("[\\r\\n\\t]")));
        part->replace(QLatin1Char('*'), QStringLiteral("×")).replace(QLatin1Char('/'), QStringLiteral("÷")).replace(QLatin1Char('-'), Minus);
    }
    change(before + after, before.size());
}

void Calc::paste(const QString &text)
{
    if (text.trimmed().isEmpty())
        return;
    if (programmer()) {
        QString plain = Programmer::ungroup(text.simplified().toUpper(), m_format.group);
        plain.replace(QLatin1Char('*'), QStringLiteral("×")).replace(QLatin1Char('/'), QStringLiteral("÷")).replace(QLatin1Char('-'), Minus);
        plain.remove(QRegularExpression(QStringLiteral("\\b0[XB](?=[0-9A-F])")));
        insert(plain);
        return;
    }
    insert(ungrouped(Text::fromClipboard(text, m_format)));
}

void Calc::backspace(bool forward)
{
    if (m_text.isEmpty())
        return;
    QString before = ungrouped(m_text.left(m_start)), after = ungrouped(m_text.mid(m_end));
    if (m_start == m_end) {
        if (forward) {
            after.remove(0, 1);
        } else {
            // names go away as one: sin(, AND
            static const QRegularExpression name(QStringLiteral("(\\p{L}+(10|⁻¹)?\\(|[√∛]\\(| ?(NAND|AND|NOR|XOR|OR|NOT|MOD|<<|>>) ?|.)$"));
            before.chop(name.match(before).capturedLength());
        }
    }
    const bool wasFinished = m_finished;
    m_undo.append({m_text, m_previous, m_shown, m_cursor, wasFinished});
    m_finished = false;
    m_previous.clear();
    change(before + after, before.size(), false);
}

void Calc::parenthesis()
{
    const QString before = m_text.left(m_start);
    const bool close = !m_finished && before.count(QLatin1Char('(')) > before.count(QLatin1Char(')')) && endsOperand(before);
    insert(close ? QStringLiteral(")") : QStringLiteral("("));
}

void Calc::negate()
{
    // the number that ends at the cursor
    const QString before = ungrouped(m_text.left(m_start)), after = ungrouped(m_text.mid(m_end));
    static const QRegularExpression operand(QStringLiteral("(\\(−)?([\\dA-F.,٫]+)$"));
    const auto match = operand.match(before);
    if (!match.hasMatch()) {
        insert(Minus);
        return;
    }
    const QString head = before.left(match.capturedStart());
    QString number;
    if (match.capturedLength(1))
        number = match.captured(2);
    else if (head == Minus)
        number = match.captured(2);
    else
        number = (head.isEmpty() ? Minus : QStringLiteral("(−")) + match.captured(2);
    const QString start = head == Minus && !match.capturedLength(1) ? QString() : head;
    m_undo.append({m_text, m_previous, m_shown, m_cursor, m_finished});
    m_finished = false;
    m_previous.clear();
    change(start + number + after, start.size() + number.size(), false);
}

void Calc::random()
{
    QString number = QString::number(QRandomGenerator::global()->generateDouble(), 'f', 9);
    insert(number.replace(QLatin1Char('.'), m_format.point));
}

void Calc::clear()
{
    if (m_text.isEmpty() && m_previous.isEmpty() && m_error.isEmpty())
        return;
    m_undo.append({m_text, m_previous, m_shown, m_cursor, m_finished});
    m_finished = false;
    m_previous.clear();
    change({}, 0, false);
}

void Calc::undo()
{
    if (m_undo.isEmpty())
        return;
    const State state = m_undo.takeLast();
    m_text = state.text;
    m_previous = state.previous;
    m_shown = state.shown;
    m_finished = state.finished;
    m_cursor = m_start = m_end = state.cursor;
    Q_EMIT textChanged();
    refresh();
}

void Calc::copy(const QString &text)
{
    QString out = text;
    if (out.isEmpty())
        out = converter() || (!m_finished && !m_preview.isEmpty()) ? m_preview : m_text;
    if (!out.isEmpty())
        QGuiApplication::clipboard()->setText(out.replace(QChar(0x2212), QLatin1Char('-')));
}

void Calc::pasteClipboard()
{
    paste(QGuiApplication::clipboard()->text());
}

// --- results

QString Calc::forEngine(const QString &text) const
{
    QString out = text;
    if (!m_shown.isEmpty()) {
        // the result on the screen is rounded; 1 ÷ 3 × 3 has to be 1
        const QRegularExpression shown(QStringLiteral("(?<![\\p{L}\\d.,])%1(?![\\p{L}\\d]|[.,]\\d)").arg(QRegularExpression::escape(m_shown)));
        const auto match = shown.match(out);
        if (match.hasMatch())
            out.replace(match.capturedStart(), match.capturedLength(), QLatin1Char('(') + Engine::answer() + QLatin1Char(')'));
    }
    return Text::toEngine(out, m_format);
}

QString Calc::localized(const QString &engineText) const
{
    QString out = Text::fromEngine(engineText, m_format);
    return out.replace(QStringLiteral("||"), tr("or")).replace(QStringLiteral("&&"), tr("and"));
}

QString Calc::message(Engine::Error error) const
{
    switch (error) {
    case Engine::Error::DivisionByZero:
        return tr("Can’t divide by zero");
    case Engine::Error::Undefined:
        return tr("Undefined");
    case Engine::Error::NoSolution:
        return tr("No real solution");
    case Engine::Error::TooSlow:
        return tr("Too large to calculate");
    default:
        return tr("Can’t understand this");
    }
}

QString Calc::message(Programmer::Error error)
{
    switch (error) {
    case Programmer::Error::DivisionByZero:
        return tr("Can’t divide by zero");
    case Programmer::Error::TooLarge:
        return tr("Doesn’t fit in this size");
    default:
        return tr("Can’t understand this");
    }
}

void Calc::refresh()
{
    const int id = ++m_latest;
    m_error.clear();
    if (programmer()) {
        Programmer::Error error = Programmer::Error::None;
        const auto value = Programmer::evaluate(ungrouped(m_text), m_base, m_word, &error);
        m_preview.clear();
        m_value = value.value_or(0);
        if (value) {
            const QString result = Programmer::format(*value, m_base, m_word, m_format.group);
            if (result != m_text)
                m_preview = result;
        } else if (error == Programmer::Error::TooLarge) {
            m_error = message(error);
        }
        m_bases.clear();
        for (int base : {16, 10, 8, 2})
            m_bases[QString::number(base)] = Programmer::format(m_value, base, m_word, m_format.group);
        m_bitString = Programmer::format(m_value, 2, m_word).rightJustified(m_word.bits, QLatin1Char('0'));
        Q_EMIT previewChanged();
        return;
    }
    if (m_text.isEmpty() || (m_finished && !converter())) {
        m_preview.clear();
        Q_EMIT previewChanged();
        return;
    }
    const QString expression = forEngine(m_text);
    const Engine::Angle angle = engineAngle();
    const bool convert = converter(), money = m_category == 0;
    const auto &units = unitCategories().at(m_category).units;
    const QString from = QString::fromUtf8(units.at(m_from).engine), to = QString::fromUtf8(units.at(m_to).engine);
    QMetaObject::invokeMethod(&m_worker, [=, this] {
        if (id != m_latest)
            return;
        const Engine::Result result = convert ? m_engine->convert(expression, from, to, angle, LiveTimeout, money) : m_engine->evaluate(expression, angle, LiveTimeout);
        QMetaObject::invokeMethod(this, [=, this] {
            if (id == m_latest)
                show(result);
        });
    });
}

// While typing there are no errors, only results that aren't there yet.
void Calc::show(const Engine::Result &result)
{
    m_preview = result.ok() ? localized(result.text) : QString();
    if (!converter() && m_preview == m_text)
        m_preview.clear();
    Q_EMIT previewChanged();
}

void Calc::equals()
{
    if (m_text.isEmpty() || (m_finished && !converter()))
        return;
    if (programmer()) {
        Programmer::Error error = Programmer::Error::None;
        const auto value = Programmer::evaluate(ungrouped(m_text), m_base, m_word, &error);
        if (value) {
            finish(m_text, Programmer::format(*value, m_base, m_word, m_format.group));
        } else {
            m_error = message(error);
            Q_EMIT previewChanged();
        }
        return;
    }
    const QString expression = forEngine(m_text);
    const Engine::Angle angle = engineAngle();
    if (converter()) {
        const auto &units = unitCategories().at(m_category).units;
        const bool money = m_category == 0;
        const Unit from = units.at(m_from), to = units.at(m_to);
        const auto result = ask([&](Engine &engine) { return engine.convert(expression, QString::fromUtf8(from.engine), QString::fromUtf8(to.engine), angle, FinalTimeout, money); });
        m_preview = result.ok() ? localized(result.text) : QString();
        m_error = result.ok() ? QString() : message(result.error);
        Q_EMIT previewChanged();
        if (result.ok())
            remember(m_text + QLatin1Char(' ') + QString::fromUtf8(from.symbol), m_preview + QLatin1Char(' ') + QString::fromUtf8(to.symbol));
        return;
    }
    const auto result = ask([&](Engine &engine) { return engine.evaluate(expression, angle, FinalTimeout, "ans"); });
    if (result.ok()) {
        finish(m_text, localized(result.text));
        return;
    }
    m_preview.clear();
    m_error = message(result.error);
    Q_EMIT previewChanged();
}

void Calc::finish(const QString &expression, const QString &result)
{
    m_undo.append({m_text, m_previous, m_shown, m_cursor, m_finished});
    if (expression != result)
        remember(expression, result);
    m_previous = expression;
    m_text = result;
    m_shown = programmer() ? QString() : result;
    m_cursor = m_start = m_end = m_text.size();
    m_finished = true;
    Q_EMIT textChanged();
    refresh();
}

void Calc::useMemory(const QString &key)
{
    if (key == QLatin1String("MC")) {
        ask([](Engine &engine) { return engine.evaluate(QStringLiteral("0"), Engine::Angle::Degrees, FinalTimeout, "mem"); });
        m_memory.clear();
        Q_EMIT memoryChanged();
        refresh();
        return;
    }
    if (key == QLatin1String("MR")) {
        if (!m_memory.isEmpty())
            insert(ungrouped(m_memory));
        return;
    }
    if (m_text.isEmpty())
        return;
    const QString sum = QStringLiteral("%1%2(%3)").arg(Engine::memory(), key == QLatin1String("M+") ? QStringLiteral("+") : QStringLiteral("-"), forEngine(m_text));
    const Engine::Angle angle = engineAngle();
    const auto result = ask([&](Engine &engine) { return engine.evaluate(sum, angle, FinalTimeout, "mem"); });
    if (result.ok()) {
        m_memory = localized(result.text);
        Q_EMIT memoryChanged();
        refresh();
    } else {
        m_error = message(result.error);
        Q_EMIT previewChanged();
    }
}

// --- history

void Calc::remember(const QString &expression, const QString &result)
{
    QVariantMap entry{{QStringLiteral("text"), expression}, {QStringLiteral("result"), result}};
    if (programmer())
        entry[QStringLiteral("base")] = m_base;
    if (!m_history.isEmpty() && m_history.first().toMap() == entry)
        return;
    m_history.prepend(entry);
    if (m_history.size() > HistorySize)
        m_history.resize(HistorySize);
    saveHistory();
    Q_EMIT historyChanged();
}

void Calc::saveHistory() const
{
    QDir().mkpath(QFileInfo(historyFile()).path());
    QSaveFile file(historyFile());
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    file.write(QJsonDocument(QJsonArray::fromVariantList(m_history)).toJson(QJsonDocument::Compact));
    file.commit();
}

void Calc::recall(int index)
{
    if (index < 0 || index >= m_history.size())
        return;
    const QVariantMap entry = m_history.at(index).toMap();
    const int base = entry.value(QStringLiteral("base")).toInt();
    const QString text = entry.value(QStringLiteral("text")).toString();
    if (base) {
        setMode(QStringLiteral("programmer"));
        if (base != m_base)
            setBase(base);
    } else if (programmer() || converter()) {
        setMode(QStringLiteral("basic"));
    }
    m_undo.append({m_text, m_previous, m_shown, m_cursor, m_finished});
    m_finished = false;
    m_previous.clear();
    m_shown.clear();
    const QString plain = ungrouped(text);
    change(plain, plain.size(), false);
}

void Calc::forget(int index)
{
    if (index < 0 || index >= m_history.size())
        return;
    m_history.removeAt(index);
    saveHistory();
    Q_EMIT historyChanged();
}

void Calc::clearHistory()
{
    m_history.clear();
    saveHistory();
    Q_EMIT historyChanged();
}

// --- programmer

void Calc::setBase(int base)
{
    if (base == m_base)
        return;
    // "−5" of a result is a number, not an operation, and in the other bases it has no sign
    const auto value = m_finished ? Programmer::evaluate(ungrouped(m_text), m_base, m_word) : std::nullopt;
    const QString text = value ? Programmer::format(*value, base, m_word) : Programmer::rebase(ungrouped(m_text), m_base, base, m_word);
    m_base = base;
    m_settings.setValue(QStringLiteral("base"), base);
    m_undo.clear();
    m_previous.clear();
    change(text, text.size(), false);
    Q_EMIT wordChanged();
}

void Calc::setBits(int bits)
{
    if (bits == m_word.bits)
        return;
    m_word.bits = bits;
    m_settings.setValue(QStringLiteral("bits"), bits);
    if (m_finished) { // a result is cut to the size, as a cast does
        const QString text = Programmer::format(m_value, m_base, m_word);
        change(text, text.size(), false);
    }
    Q_EMIT wordChanged();
    refresh();
}

void Calc::setSigned(bool isSigned)
{
    if (isSigned == m_word.isSigned)
        return;
    const quint64 value = m_value;
    m_word.isSigned = isSigned;
    m_settings.setValue(QStringLiteral("signed"), isSigned);
    if (m_finished) {
        const QString text = Programmer::format(value, m_base, m_word);
        change(text, text.size(), false);
    }
    Q_EMIT wordChanged();
    refresh();
}

void Calc::toggleBit(int bit)
{
    if (bit < 0 || bit >= m_word.bits)
        return;
    const QString text = Programmer::format(m_value ^ (quint64(1) << bit), m_base, m_word);
    m_undo.append({m_text, m_previous, m_shown, m_cursor, m_finished});
    m_previous.clear();
    m_finished = true; // a value, typing starts another one
    change(text, text.size(), false);
}

// --- converter

QVariantList Calc::categories() const
{
    QVariantList list;
    for (const UnitCategory &category : unitCategories())
        list.append(QVariantMap{{QStringLiteral("name"), QCoreApplication::translate("Units", category.name)}, {QStringLiteral("symbol"), QString()}});
    return list;
}

QVariantList Calc::units() const
{
    QVariantList list;
    for (const Unit &unit : unitCategories().at(m_category).units)
        list.append(QVariantMap{{QStringLiteral("name"), QCoreApplication::translate("Units", unit.name)}, {QStringLiteral("symbol"), QString::fromUtf8(unit.symbol)}});
    return list;
}

void Calc::loadUnits()
{
    const UnitCategory &category = unitCategories().at(m_category);
    const auto saved = m_settings.value(QStringLiteral("units/") + QLatin1String(category.id)).toStringList();
    const auto find = [&](int index, int fallback) {
        for (int i = 0; saved.size() == 2 && i < category.units.size(); ++i)
            if (QString::fromUtf8(category.units[i].symbol) == saved[index])
                return i;
        return fallback;
    };
    m_from = find(0, category.from);
    m_to = find(1, category.to);
}

void Calc::saveUnits()
{
    const UnitCategory &category = unitCategories().at(m_category);
    m_settings.setValue(QStringLiteral("units/") + QLatin1String(category.id),
                        QStringList{QString::fromUtf8(category.units[m_from].symbol), QString::fromUtf8(category.units[m_to].symbol)});
    Q_EMIT unitsChanged();
    refresh();
}

void Calc::setCategory(int category)
{
    if (category == m_category || category < 0 || category >= unitCategories().size())
        return;
    m_category = category;
    m_settings.setValue(QStringLiteral("category"), category);
    loadUnits();
    Q_EMIT unitsChanged();
    refresh();
}

void Calc::setFrom(int unit)
{
    if (unit < 0 || unit >= unitCategories().at(m_category).units.size())
        return;
    if (unit == m_to)
        m_to = m_from;
    m_from = unit;
    saveUnits();
}

void Calc::setTo(int unit)
{
    if (unit < 0 || unit >= unitCategories().at(m_category).units.size())
        return;
    if (unit == m_from)
        m_from = m_to;
    m_to = unit;
    saveUnits();
}

void Calc::swapUnits()
{
    std::swap(m_from, m_to);
    saveUnits();
}

QString Calc::ratesDate() const
{
    if (!m_rates.isValid())
        return {};
    const QLocale locale; // the C one has no separators in its dates
    return locale.language() == QLocale::C ? m_rates.date().toString(Qt::ISODate) : locale.toString(m_rates.date(), QLocale::ShortFormat);
}

void Calc::updateRates()
{
    if (m_download)
        return;
    m_ratesState = QStringLiteral("loading");
    Q_EMIT ratesChanged();
    // the download takes seconds and only writes files, so the engine goes on meanwhile
    auto ok = std::make_shared<bool>(false);
    m_download.reset(QThread::create([ok] { *ok = Engine::downloadRates(); }));
    connect(m_download.get(), &QThread::finished, this, [this, ok] {
        m_download.release()->deleteLater();
        const QDateTime rates = ask([&](Engine &engine) {
            if (*ok)
                engine.loadRates();
            return engine.ratesTime();
        });
        m_rates = rates;
        m_ratesState = *ok ? QStringLiteral("done") : QStringLiteral("failed");
        Q_EMIT ratesChanged();
        refresh();
    });
    m_download->start();
}
