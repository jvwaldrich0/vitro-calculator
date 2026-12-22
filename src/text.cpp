// SPDX-License-Identifier: GPL-3.0-or-later
#include "text.h"

#include <QLocale>
#include <QRegularExpression>
#include <QSet>

using RE = QRegularExpression;

namespace
{
template<typename F>
QString replaceAll(const QString &text, const RE &re, F replacement)
{
    QString out;
    qsizetype last = 0;
    for (auto it = re.globalMatch(text); it.hasNext();) {
        const auto match = it.next();
        out += QStringView(text).mid(last, match.capturedStart() - last);
        out += replacement(match);
        last = match.capturedEnd();
    }
    return out + QStringView(text).mid(last);
}

QString groupDigits(QString digits, const QString &separator)
{
    for (qsizetype i = digits.size() - 3; i > 0; i -= 3)
        digits.insert(i, separator);
    return digits;
}
}

namespace Text
{
Format Format::named(const QString &choice)
{
    if (choice == QLatin1String("comma"))
        return {QStringLiteral(","), QStringLiteral(".")};
    if (choice == QLatin1String("point"))
        return {};
    const QLocale locale;
    Format format{locale.decimalPoint(), locale.groupSeparator()};
    if (format.group.isEmpty() || format.group == format.point)
        format.group = QChar(0x202f);
    return format;
}

QString group(const QString &text, const Format &format)
{
    // not the digits of names (log10), of 0xFF or of decimals
    const RE re(QStringLiteral("(?<![\\p{L}\\d_%1])\\d{4,}(?![\\dxb])").arg(RE::escape(format.point)));
    return replaceAll(text, re, [&](const auto &match) { return groupDigits(match.captured(), format.group); });
}

QString ungroup(const QString &text, const Format &format)
{
    return QString(text).remove(format.group);
}

QString fromClipboard(const QString &text, const Format &format)
{
    QString out = text.simplified();
    out.replace(QChar(0x00a0), QString()).replace(QChar(0x202f), QString());
    static const RE number(QStringLiteral("\\d[\\d.,]*\\d"));
    qsizetype last = 0;
    QString result;
    for (auto it = number.globalMatch(out); it.hasNext();) {
        const auto match = it.next();
        result += QStringView(out).mid(last, match.capturedStart() - last);
        last = match.capturedEnd();
        QString token = match.captured();
        const qsizetype comma = token.lastIndexOf(QLatin1Char(',')), point = token.lastIndexOf(QLatin1Char('.'));
        if (comma >= 0 && point >= 0) { // the last one is the decimal separator
            token.remove(QLatin1Char(comma > point ? '.' : ','));
            token.replace(QLatin1Char(comma > point ? ',' : '.'), format.point);
        } else if (comma >= 0 || point >= 0) {
            const QString used = QLatin1String(comma >= 0 ? "," : ".");
            const bool thousands = RE(QStringLiteral("^\\d{1,3}(%1\\d{3})+$").arg(RE::escape(used))).match(token).hasMatch();
            if (used == QLatin1String(",") && format.point != used && wantsArguments(result))
                token.replace(used, QStringLiteral(";"));
            else if (thousands && (used == format.group || token.count(used) > 1))
                token.remove(used);
            else
                token.replace(used, format.point);
        }
        result += token;
    }
    result += QStringView(out).mid(last);
    static const RE minus(QStringLiteral("[-–]"));
    return group(result.replace(QLatin1Char('*'), QChar(0x00d7)).replace(QLatin1Char('/'), QChar(0x00f7)).replace(minus, QString(QChar(0x2212))), format);
}

QString toEngine(const QString &text, const Format &format)
{
    QString out = ungroup(text, format);
    if (format.point != QLatin1String("."))
        out.replace(format.point, QStringLiteral("."));
    out.replace(QLatin1Char(';'), QLatin1Char(','));
    out.replace(QChar(0x00d7), QLatin1Char('*')).replace(QChar(0x00f7), QLatin1Char('/')).replace(QChar(0x2212), QLatin1Char('-'));
    out.replace(QStringLiteral("∛("), QStringLiteral("cbrt(")).replace(QStringLiteral("nCr("), QStringLiteral("comb("));
    static const RE inverse(QStringLiteral("(sinh?|cosh?|tanh?)⁻¹"));
    out.replace(inverse, QStringLiteral("a\\1"));
    static const RE percentOf(QStringLiteral("%\\s*(of|de|do|da)\\s+"));
    out.replace(percentOf, QStringLiteral("%*"));
    static const RE into(QStringLiteral("\\s(em|para)\\s+"));
    out.replace(into, QStringLiteral(" to "));
    // On a calculator log is base 10; the engine wants to be told.
    for (qsizetype at = out.indexOf(QLatin1String("log(")); at >= 0; at = out.indexOf(QLatin1String("log("), at + 4)) {
        int depth = 0;
        bool base = false;
        for (qsizetype i = at + 3; i < out.size(); ++i) {
            if (out[i] == QLatin1Char('('))
                ++depth;
            else if (out[i] == QLatin1Char(')') && --depth == 0)
                break;
            else if (out[i] == QLatin1Char(',') && depth == 1)
                base = true;
        }
        if (!base && (at == 0 || !out[at - 1].isLetter()))
            out.replace(at, 4, QStringLiteral("log10("));
    }
    return out;
}

QString fromEngine(const QString &text, const Format &format)
{
    static const RE date(QStringLiteral("\\d{4}-\\d\\d-\\d\\d"));
    if (date.match(text).hasMatch())
        return QString(text).remove(QLatin1Char('"'));
    static const RE number(QStringLiteral("(?<![\\p{L}\\d_.])(\\d+)(?:\\.(\\d+))?"));
    QString out = replaceAll(text, number, [&](const auto &match) {
        QString decimals = match.captured(2);
        while (decimals.endsWith(QLatin1Char('0')))
            decimals.chop(1);
        const QString whole = match.captured(1);
        return (whole.size() > 3 ? groupDigits(whole, format.group) : whole) + (decimals.isEmpty() ? QString() : format.point + decimals);
    });
    out.replace(QStringLiteral(" ∕ "), QStringLiteral("/")); // km ∕ h
    return out.replace(QChar(0x2215), QLatin1Char('/')).replace(QChar(0x22c5), QChar(0x00d7));
}

bool wantsArguments(const QString &text)
{
    static const QSet<QString> functions{QStringLiteral("log"), QStringLiteral("root"), QStringLiteral("max"), QStringLiteral("min"), QStringLiteral("gcd"),
                                         QStringLiteral("lcm"), QStringLiteral("mod"), QStringLiteral("rem"), QStringLiteral("nCr"), QStringLiteral("comb"),
                                         QStringLiteral("perm"), QStringLiteral("round"), QStringLiteral("atan2"), QStringLiteral("sum"), QStringLiteral("mean"),
                                         QStringLiteral("average"), QStringLiteral("total"), QStringLiteral("stdev"), QStringLiteral("integrate"), QStringLiteral("diff")};
    int depth = 0;
    for (qsizetype i = text.size() - 1; i >= 0; --i) {
        if (text[i] == QLatin1Char(')')) {
            ++depth;
        } else if (text[i] == QLatin1Char('(') && --depth < 0) {
            qsizetype start = i;
            while (start > 0 && text[start - 1].isLetterOrNumber())
                --start;
            return functions.contains(text.mid(start, i - start));
        }
    }
    return false;
}

bool hasUnknown(const QString &text)
{
    static const RE unknown(QStringLiteral("(?<!\\p{L})[xyz](?!\\p{L})"));
    return unknown.match(text).hasMatch();
}
}
