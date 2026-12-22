// SPDX-License-Identifier: GPL-3.0-or-later
#include "programmer.h"

#include <QList>

namespace
{
using Programmer::Error;
using Programmer::Word;

const QChar Thin(0x202f);

struct Token {
    enum Kind { Number, Operator, Open, Close, End } kind = End;
    QString text;
    qsizetype start = 0;
};

int digit(QChar c)
{
    const ushort u = c.toUpper().unicode();
    return u >= '0' && u <= '9' ? u - '0' : u >= 'A' && u <= 'F' ? u - 'A' + 10 : 99;
}

// Words come before digits: AND begins with a hexadecimal digit.
bool tokenize(const QString &text, int base, QList<Token> *tokens)
{
    static const QStringList operators{QStringLiteral("NAND"), QStringLiteral("AND"), QStringLiteral("NOR"), QStringLiteral("XOR"), QStringLiteral("NOT"), QStringLiteral("MOD"),
                                       QStringLiteral("OR"), QStringLiteral("<<"), QStringLiteral(">>"), QStringLiteral("+"), QStringLiteral("−"), QStringLiteral("×"), QStringLiteral("÷")};
    for (qsizetype i = 0; i < text.size();) {
        if (text[i].isSpace()) {
            ++i;
            continue;
        }
        Token token{Token::End, {}, i};
        for (const QString &name : operators) {
            if (QStringView(text).mid(i).startsWith(name)) {
                token = {Token::Operator, name, i};
                break;
            }
        }
        if (token.kind == Token::End && (text[i] == QLatin1Char('(') || text[i] == QLatin1Char(')')))
            token = {text[i] == QLatin1Char('(') ? Token::Open : Token::Close, text[i], i};
        if (token.kind == Token::End) {
            qsizetype end = i;
            while (end < text.size() && digit(text[end]) < base)
                ++end;
            if (end == i)
                return false;
            token = {Token::Number, text.mid(i, end - i), i};
        }
        i += token.text.size();
        tokens->append(token);
    }
    return true;
}

class Parser
{
public:
    Parser(const QList<Token> &tokens, int base, Word word)
        : m_tokens(tokens), m_base(base), m_word(word)
    {
    }

    std::optional<quint64> run(Error *error)
    {
        const quint64 value = binary(0);
        if (m_error == Error::None && m_at < m_tokens.size())
            m_error = Error::Syntax;
        if (error)
            *error = m_error;
        return m_error == Error::None ? std::optional(value & m_word.mask()) : std::nullopt;
    }

private:
    static int level(const QString &op)
    {
        static const QList<QStringList> levels{{QStringLiteral("OR"), QStringLiteral("NOR")}, {QStringLiteral("XOR")}, {QStringLiteral("AND"), QStringLiteral("NAND")},
                                               {QStringLiteral("<<"), QStringLiteral(">>")}, {QStringLiteral("+"), QStringLiteral("−")},
                                               {QStringLiteral("×"), QStringLiteral("÷"), QStringLiteral("MOD")}};
        for (int i = 0; i < levels.size(); ++i)
            if (levels[i].contains(op))
                return i;
        return -1;
    }

    quint64 fail(Error error)
    {
        if (m_error == Error::None)
            m_error = error;
        return 0;
    }

    quint64 binary(int minimum)
    {
        quint64 left = unary();
        while (m_error == Error::None && m_at < m_tokens.size() && m_tokens[m_at].kind == Token::Operator) {
            const QString op = m_tokens[m_at].text;
            const int precedence = level(op);
            if (precedence < minimum)
                break;
            ++m_at;
            left = apply(op, left, binary(precedence + 1)) & m_word.mask();
        }
        return left;
    }

    quint64 unary()
    {
        // Not recursive for the signs: a long paste must not use up the stack.
        if (m_at >= m_tokens.size() || ++m_depth > 500)
            return fail(Error::Syntax);
        const Token token = m_tokens[m_at++];
        quint64 value = 0;
        if (token.kind == Token::Number) {
            bool ok = false;
            value = token.text.toULongLong(&ok, m_base);
            if (!ok || value > m_word.mask())
                fail(Error::TooLarge);
        } else if (token.kind == Token::Open) {
            value = binary(0);
            if (m_at < m_tokens.size() && m_tokens[m_at++].kind != Token::Close) // the last ones may be missing
                fail(Error::Syntax);
        } else if (token.text == QStringLiteral("−")) {
            value = (0 - unary()) & m_word.mask();
        } else if (token.text == QLatin1String("NOT")) {
            value = ~unary() & m_word.mask();
        } else {
            fail(Error::Syntax);
        }
        --m_depth;
        return value;
    }

    quint64 apply(const QString &op, quint64 a, quint64 b)
    {
        if (op == QLatin1String("+"))
            return a + b;
        if (op == QStringLiteral("−"))
            return a - b;
        if (op == QStringLiteral("×"))
            return a * b;
        if (op == QLatin1String("AND"))
            return a & b;
        if (op == QLatin1String("NAND"))
            return ~(a & b);
        if (op == QLatin1String("OR"))
            return a | b;
        if (op == QLatin1String("NOR"))
            return ~(a | b);
        if (op == QLatin1String("XOR"))
            return a ^ b;
        const qint64 sa = m_word.toSigned(a), sb = m_word.toSigned(b);
        if (op == QLatin1String("<<") || op == QLatin1String(">>")) {
            const bool left = op == QLatin1String("<<");
            if (b >= quint64(m_word.bits)) // also a negative count
                return !left && m_word.isSigned && sa < 0 ? ~quint64(0) : 0;
            return left ? a << b : m_word.isSigned ? quint64(sa >> b) : a >> b;
        }
        if (b == 0)
            return fail(Error::DivisionByZero);
        const bool divide = op == QStringLiteral("÷");
        if (!m_word.isSigned)
            return divide ? a / b : a % b;
        if (sb == -1) // the smallest number has no positive counterpart
            return divide ? 0 - a : 0;
        return quint64(divide ? sa / sb : sa % sb);
    }

    const QList<Token> &m_tokens;
    int m_base;
    Word m_word;
    qsizetype m_at = 0;
    int m_depth = 0;
    Error m_error = Error::None;
};

QString groupNumber(QString digits, int base, const QString &decimalGroup)
{
    const int size = base == 10 || base == 8 ? 3 : 4;
    for (qsizetype i = digits.size() - size; i > 0; i -= size)
        digits.insert(i, base == 10 ? decimalGroup : QString(Thin));
    return digits;
}
}

namespace Programmer
{
qint64 Word::toSigned(quint64 value) const
{
    if (bits < 64 && value >> (bits - 1) & 1)
        value |= ~mask();
    return qint64(value);
}

std::optional<quint64> evaluate(const QString &text, int base, Word word, Error *error)
{
    QList<Token> tokens;
    if (!tokenize(text, base, &tokens) || tokens.isEmpty()) {
        if (error)
            *error = Error::Syntax;
        return std::nullopt;
    }
    return Parser(tokens, base, word).run(error);
}

QString format(quint64 value, int base, Word word, const QString &decimalGroup)
{
    value &= word.mask();
    const qint64 number = word.toSigned(value);
    const bool negative = base == 10 && word.isSigned && number < 0;
    const QString digits = QString::number(negative ? 0 - quint64(number) : value, base).toUpper();
    return (negative ? QStringLiteral("−") : QString()) + (decimalGroup.isNull() ? digits : groupNumber(digits, base, decimalGroup));
}

QString group(const QString &text, int base, const QString &decimalGroup)
{
    QList<Token> tokens;
    if (!tokenize(text, base, &tokens))
        return text;
    QString out = text;
    for (qsizetype i = tokens.size() - 1; i >= 0; --i)
        if (tokens[i].kind == Token::Number)
            out.replace(tokens[i].start, tokens[i].text.size(), groupNumber(tokens[i].text, base, decimalGroup));
    return out;
}

QString ungroup(const QString &text, const QString &decimalGroup)
{
    return QString(text).remove(Thin).remove(decimalGroup);
}

QString rebase(const QString &text, int from, int to, Word word)
{
    QList<Token> tokens;
    if (!tokenize(text, from, &tokens))
        return {};
    QString out = text;
    const Word plain{word.bits, false};
    for (qsizetype i = tokens.size() - 1; i >= 0; --i) {
        if (tokens[i].kind != Token::Number)
            continue;
        bool ok = false;
        const quint64 value = tokens[i].text.toULongLong(&ok, from);
        if (!ok)
            return {};
        out.replace(tokens[i].start, tokens[i].text.size(), format(value, to, plain));
    }
    return out;
}
}
