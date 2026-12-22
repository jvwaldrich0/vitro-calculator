// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

// Between what people read and type (1.234,5 × 2) and what the engine reads (1234.5*2).
namespace Text
{
struct Format {
    QString point = QStringLiteral(".");
    QString group = QStringLiteral(",");
    // "auto" follows the system, "comma" is 1.234,5 and "point" is 1,234.5
    static Format named(const QString &choice);
};

QString group(const QString &text, const Format &format);
QString ungroup(const QString &text, const Format &format);
// Text from outside, where the separators may be of another country.
QString fromClipboard(const QString &text, const Format &format);
QString toEngine(const QString &text, const Format &format);
QString fromEngine(const QString &text, const Format &format);

// The function whose parentheses are still open at the end of text takes several arguments.
bool wantsArguments(const QString &text);
// Has x, y or z on their own, so = is part of an equation.
bool hasUnknown(const QString &text);
}
