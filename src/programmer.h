// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>
#include <optional>

// Integers of a fixed size, that wrap around as in C. ^ and | are bitwise here.
namespace Programmer
{
struct Word {
    int bits = 64;
    bool isSigned = true;
    quint64 mask() const { return bits >= 64 ? ~quint64(0) : (quint64(1) << bits) - 1; }
    qint64 toSigned(quint64 value) const;
};

enum class Error { None, Syntax, DivisionByZero, TooLarge };

// Spaces, and thousands separators, are ignored inside of numbers.
std::optional<quint64> evaluate(const QString &text, int base, Word word, Error *error = nullptr);
QString format(quint64 value, int base, Word word, const QString &group = {});
// Adds the separators to the numbers of an expression, and takes them out.
QString group(const QString &text, int base, const QString &decimalGroup);
QString ungroup(const QString &text, const QString &decimalGroup);
// The same expression with its numbers in another base.
QString rebase(const QString &text, int from, int to, Word word);
}
