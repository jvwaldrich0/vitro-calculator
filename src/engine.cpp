// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include "text.h"

#include <QRegularExpression>
#include <QSet>
#include <libqalculate/qalculate.h>

Engine::Engine()
    : m_calculator(new Calculator)
{
    CALCULATOR->useDecimalPoint();
    CALCULATOR->loadExchangeRates();
    CALCULATOR->loadGlobalDefinitions();
    CALCULATOR->setPrecision(15);
    CALCULATOR->setExchangeRatesWarningEnabled(false);
    // An expression may come from the clipboard, and it is evaluated while it is typed.
    // These run programs, read and write files, or open windows.
    for (const char *name : {"command", "load", "export", "plot"})
        while (MathFunction *function = CALCULATOR->getActiveFunction(name))
            function->setActive(false);
    m_answer = static_cast<KnownVariable *>(CALCULATOR->addVariable(new KnownVariable("", answer().toStdString(), m_zero)));
    m_memory = static_cast<KnownVariable *>(CALCULATOR->addVariable(new KnownVariable("", memory().toStdString(), m_zero)));
}

Engine::~Engine()
{
    CALCULATOR->terminateThreads();
}

Engine::Result Engine::evaluate(const QString &expression, Angle angle, int timeout, const char *keep)
{
    return run(expression, angle, timeout, keep, false, false);
}

Engine::Result Engine::convert(const QString &value, const QString &from, const QString &to, Angle angle, int timeout, bool money)
{
    // a value with a unit of its own would be multiplied by this one
    static const QRegularExpression number(QStringLiteral("^[^\\p{L}\\p{Sc}°]+(E[^\\p{L}\\p{Sc}°]+)?$"));
    const Result plain = run(value, angle, timeout, nullptr, false, false);
    if (!plain.ok())
        return plain;
    if (!number.match(plain.text).hasMatch())
        return {{}, Error::Syntax};
    return run(QStringLiteral("(%1) %2 to %3").arg(value, from, to), angle, timeout, nullptr, true, money);
}

// The engine reads a word it doesn't know as a product of units: foo is femto-something.
bool Engine::knows(const QString &expression) const
{
    static const QSet<QString> operators{QStringLiteral("to"), QStringLiteral("mod"), QStringLiteral("rem"), QStringLiteral("and"), QStringLiteral("or"),
                                         QStringLiteral("xor"), QStringLiteral("not"), QStringLiteral("per"), QStringLiteral("E"),
                                         // read as the product that they are
                                         QStringLiteral("Wh"), QStringLiteral("kWh"), QStringLiteral("MWh"), QStringLiteral("GWh"), QStringLiteral("Ah"), QStringLiteral("mAh")};
    static const QRegularExpression word(QStringLiteral("0x[\\dA-Fa-f]+|[\\p{L}_]+\\d*"));
    static const QRegularExpression unknowns(QStringLiteral("^[xyzeiπ]+$"));
    const auto exists = [](const std::string &name) { return CALCULATOR->getActiveFunction(name) || CALCULATOR->getActiveVariable(name) || CALCULATOR->getActiveUnit(name); };
    for (auto it = word.globalMatch(expression); it.hasNext();) {
        QString name = it.next().captured();
        if (name.startsWith(QLatin1String("0x")) || exists(name.toStdString()))
            continue;
        while (name.back().isDigit())
            name.chop(1);
        if (operators.contains(name) || unknowns.match(name).hasMatch() || exists(name.toStdString()))
            continue;
        bool prefixed = false;
        for (qsizetype i = 1; i < name.size() && !prefixed; ++i)
            prefixed = CALCULATOR->getPrefix(name.left(i).toStdString()) && CALCULATOR->getActiveUnit(name.mid(i).toStdString());
        if (!prefixed)
            return false;
    }
    return true;
}

Engine::Result Engine::run(const QString &expression, Angle angle, int timeout, const char *keep, bool numberOnly, bool money)
{
    if (!knows(expression))
        return {{}, Error::Syntax};
    EvaluationOptions eo;
    eo.approximation = APPROXIMATION_APPROXIMATE;
    eo.mixed_units_conversion = MIXED_UNITS_CONVERSION_NONE;
    eo.parse_options.unknowns_enabled = false;
    eo.parse_options.limit_implicit_multiplication = false;
    eo.parse_options.angle_unit = angle == Angle::Degrees ? ANGLE_UNIT_DEGREES : angle == Angle::Radians ? ANGLE_UNIT_RADIANS : ANGLE_UNIT_GRADIANS;
    PrintOptions po;
    po.number_fraction_format = FRACTION_DECIMAL;
    po.interval_display = INTERVAL_DISPLAY_SIGNIFICANT_DIGITS;
    po.use_unicode_signs = true;
    po.abbreviate_names = true;

    CALCULATOR->clearMessages();
    MathStructure value;
    if (!CALCULATOR->calculate(&value, expression.toStdString(), timeout, eo) || value.isAborted())
        return {{}, Error::TooSlow};
    const MathStructure *shown = &value;
    if (numberOnly && value.isMultiplication() && value.size() > 0)
        shown = &value[0];
    if (money && shown->isNumber() && (shown->number().isZero() || shown->number().isGreaterThanOrEqualTo(1) || shown->number().isLessThanOrEqualTo(-1))) {
        po.use_max_decimals = true;
        po.max_decimals = 2;
    }
    const std::string printed = CALCULATOR->print(*shown, timeout, po);

    Error error = Error::None;
    for (CalculatorMessage *message = CALCULATOR->message(); message; message = CALCULATOR->nextMessage()) {
        const QString text = QString::fromStdString(message->message());
        if (text.contains(QLatin1String("ivision by zero")))
            error = Error::DivisionByZero;
        else if (error == Error::None && message->type() == MESSAGE_ERROR)
            error = Error::Syntax;
        else if (error == Error::None && text.contains(QLatin1String("overflow")))
            error = Error::TooSlow;
    }
    if (error != Error::None)
        return {{}, error};
    if (value.isUndefined() || value.containsInfinity() || value.isFunction() || (numberOnly && !shown->isNumber()))
        return {{}, Error::Undefined};
    if (expression.contains(QLatin1Char('=')) && Text::hasUnknown(expression) && value.isZero())
        return {{}, Error::NoSolution};
    if (keep)
        (qstrcmp(keep, "mem") == 0 ? m_memory : m_answer)->set(value);
    return {QString::fromStdString(printed), Error::None};
}

void Engine::loadRates()
{
    CALCULATOR->loadExchangeRates();
}

QDateTime Engine::ratesTime() const
{
    const time_t time = CALCULATOR->getExchangeRatesTime(1);
    return time > 0 ? QDateTime::fromSecsSinceEpoch(time) : QDateTime();
}

bool Engine::downloadRates()
{
    return CALCULATOR->fetchExchangeRates(15);
}
