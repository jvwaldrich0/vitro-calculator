// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDateTime>
#include <QString>
#include <memory>

class Calculator;
class KnownVariable;

// libqalculate. One per process, always used from the same thread.
class Engine
{
public:
    enum class Angle { Degrees, Radians, Gradians };
    enum class Error { None, Syntax, DivisionByZero, Undefined, NoSolution, TooSlow };
    struct Result {
        QString text; // with a decimal point and no thousands separators
        Error error = Error::None;
        bool ok() const { return error == Error::None && !text.isEmpty(); }
    };

    Engine();
    ~Engine();

    // keep: name of the variable that gets the exact value, "ans" or "mem"
    Result evaluate(const QString &expression, Angle angle, int timeout, const char *keep = nullptr);
    // the number alone, without the unit; money has cents
    Result convert(const QString &value, const QString &from, const QString &to, Angle angle, int timeout, bool money = false);

    void loadRates();
    QDateTime ratesTime() const;
    // Slow, uses the network; the only function that may run in another thread.
    static bool downloadRates();

    static QString answer() { return QStringLiteral("vitro_ans"); }
    static QString memory() { return QStringLiteral("vitro_mem"); }

private:
    bool knows(const QString &expression) const;
    Result run(const QString &expression, Angle angle, int timeout, const char *keep, bool numberOnly, bool money);

    std::unique_ptr<Calculator> m_calculator;
    KnownVariable *m_answer = nullptr;
    KnownVariable *m_memory = nullptr;
};
