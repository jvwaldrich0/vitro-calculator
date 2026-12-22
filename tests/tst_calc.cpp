// SPDX-License-Identifier: GPL-3.0-or-later
#include "calc.h"
#include "units.h"

#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

class TestCalc : public QObject
{
    Q_OBJECT
    std::unique_ptr<Calc> calc;

    // as the keyboard does; \n is Enter
    void keys(const QString &text)
    {
        for (const QChar c : text) {
            calc->select(calc->cursor(), calc->cursor());
            calc->type(c == QLatin1Char('\n') ? Qt::Key_Return : 0, c == QLatin1Char('\n') ? QString() : QString(c));
        }
    }
    void press(const QString &token)
    {
        calc->select(calc->cursor(), calc->cursor());
        calc->insert(token);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setApplicationName(QStringLiteral("vitro-calculator-test"));
        QSettings().clear();
        calc = std::make_unique<Calc>();
        calc->clearHistory();
    }
    void init()
    {
        calc->setMode(QStringLiteral("basic"));
        calc->setSeparators(QStringLiteral("comma"));
        calc->setAngle(QStringLiteral("deg"));
        calc->clear();
    }
    void cleanupTestCase() { calc.reset(); }

    void results_data()
    {
        QTest::addColumn<QString>("typed");
        QTest::addColumn<QString>("result");
        const auto row = [](const char *typed, const char *result) { QTest::newRow(typed) << QString::fromUtf8(typed) << QString::fromUtf8(result); };
        row("2+2*3", "8");
        row("0,1+0,2", "0,3");
        row("0.1+0.2", "0,3"); // the point of the numeric keypad
        row("1234567*2", "2.469.134");
        row("1/3", "0,333333333333333");
        row("200+10%", "220");
        row("200-10%", "180");
        row("15% de 200", "30");
        row("15% of 200", "30");
        row("-5+3", "−2");
        row("2*-3", "−6");
        row("2^10", "1.024");
        row("2^100", "1,26765060022823E30");
        row("5!", "120");
        row("(2+3", "5");
        row("sqrt(2)^2", "2");
        row("sin(30)", "0,5");
        row("cos(90)", "0");
        row("sin⁻¹(0,5)", "30");
        row("log(1000)", "3");
        row("log(8;2)", "3");
        row("2*log(100)", "4");
        row("ln(e)", "1");
        row("root(27;3)", "3");
        row("∛(27)", "3");
        row("nCr(5;2)", "10");
        row("17 mod 5", "2");
        row("abs(-3)", "3");
        row("4⁻¹", "0,25");
        row("1,5E3", "1.500");
        row("2x=8", "x = 4");
        row("5 ft to cm", "152,4 cm");
        row("5 ft para cm", "152,4 cm");
        row("100 km/h em m/s", "27,7777777777778 m/s");
        row("0xFF+1", "256");
        row("1,5 GiB para MB", "1.610,612736 MB");
        row("5 kg", "5 kg");
        row("2 kWh to MJ", "7,2 MJ");
        row("2π", "6,28318530717959");
    }
    void results()
    {
        QFETCH(QString, typed);
        QFETCH(QString, result);
        keys(typed + QLatin1Char('\n'));
        QCOMPARE(calc->error(), QString());
        QVERIFY(calc->finished());
        QCOMPARE(calc->text(), result);
    }

    void errors_data()
    {
        QTest::addColumn<QString>("typed");
        QTest::addColumn<QString>("error");
        QTest::newRow("zero") << "1/0" << QStringLiteral("Can’t divide by zero");
        QTest::newRow("0/0") << "0/0" << QStringLiteral("Can’t divide by zero");
        QTest::newRow("tan") << "tan(90)" << QStringLiteral("Undefined");
        QTest::newRow("real") << "x^2+1=0" << QStringLiteral("No real solution");
        QTest::newRow("huge") << "9^9^9^9" << QStringLiteral("Too large to calculate");
        QTest::newRow("arguments") << "root(27)" << QStringLiteral("Can’t understand this");
        QTest::newRow("word") << "foo+1" << QStringLiteral("Can’t understand this");
        QTest::newRow("sentence") << "hello world" << QStringLiteral("Can’t understand this");
    }
    void errors()
    {
        QFETCH(QString, typed);
        QFETCH(QString, error);
        keys(typed + QLatin1Char('\n'));
        QVERIFY2(!calc->finished(), qPrintable(calc->text()));
        QCOMPARE(calc->error(), error);
        press(QStringLiteral("1"));
        QCOMPARE(calc->error(), QString());
    }

    void commandsDontRun()
    {
        const QString file = QDir::tempPath() + QStringLiteral("/vitro-calculator-command");
        QFile::remove(file);
        calc->paste(QStringLiteral("command(\"touch %1\")").arg(file));
        calc->equals();
        calc->clear();
        // as the engine would get it, without the changes that paste makes
        calc->edited(QStringLiteral("command(touch; \"%1\")").arg(file), 0);
        calc->equals();
        QTest::qWait(300);
        QVERIFY(!QFile::exists(file));
    }

    void livePreview()
    {
        keys(QStringLiteral("12*12"));
        QTRY_COMPARE(calc->preview(), QStringLiteral("144"));
        keys(QStringLiteral("+"));
        QCOMPARE(calc->error(), QString());
        press(QStringLiteral("⌫"));
    }

    void separatorsWhileTyping()
    {
        keys(QStringLiteral("1234567"));
        QCOMPARE(calc->text(), QStringLiteral("1.234.567"));
        QCOMPARE(calc->cursor(), 9);
        calc->select(9, 9);
        calc->backspace();
        QCOMPARE(calc->text(), QStringLiteral("123.456"));
        // before the separator: takes the digit, not the dot
        calc->select(4, 4);
        calc->backspace();
        QCOMPARE(calc->text(), QStringLiteral("12.456"));
        QCOMPARE(calc->cursor(), 2);
        calc->setSeparators(QStringLiteral("point"));
        QCOMPARE(calc->text(), QStringLiteral("12,456"));
        calc->clear();
        keys(QStringLiteral("1.5+1,5\n")); // both keys write the separator
        QCOMPARE(calc->text(), QStringLiteral("3"));
        keys(QStringLiteral("max(1,2)\n"));
        QCOMPARE(calc->text(), QStringLiteral("2"));
    }

    void onePointPerNumber()
    {
        keys(QStringLiteral(",5,5+1,2"));
        QCOMPARE(calc->text(), QStringLiteral("0,55+1,2"));
    }

    void pasted_data()
    {
        QTest::addColumn<QString>("separators");
        QTest::addColumn<QString>("pasted");
        QTest::addColumn<QString>("text");
        QTest::newRow("1") << "comma" << "1,234.56" << "1.234,56";
        QTest::newRow("2") << "comma" << "1.234,56" << "1.234,56";
        QTest::newRow("3") << "comma" << "3.14" << "3,14";
        QTest::newRow("4") << "comma" << "1.500" << "1.500";
        QTest::newRow("5") << "point" << "1,500" << "1,500";
        QTest::newRow("6") << "point" << "1.234,56" << "1,234.56";
        QTest::newRow("7") << "point" << "max(1,2)" << "max(1;2)";
        QTest::newRow("8") << "comma" << " 2*3 - 4/2\n" << QStringLiteral("2×3 − 4÷2");
        QTest::newRow("9") << "comma" << "R$ 10" << "R$ 10";
    }
    void pasted()
    {
        QFETCH(QString, separators);
        QFETCH(QString, pasted);
        QFETCH(QString, text);
        calc->setSeparators(separators);
        calc->paste(pasted);
        QCOMPARE(calc->text(), text);
    }

    void resultGoesOn()
    {
        keys(QStringLiteral("1/3\n"));
        QCOMPARE(calc->previous(), QStringLiteral("1÷3"));
        keys(QStringLiteral("*3\n")); // exact, although the screen is rounded
        QCOMPARE(calc->text(), QStringLiteral("1"));
        keys(QStringLiteral("5"));
        QCOMPARE(calc->text(), QStringLiteral("5"));
        calc->clear();
        keys(QStringLiteral("3-11\n^2\n"));
        QCOMPARE(calc->text(), QStringLiteral("64"));
        press(QStringLiteral("√("));
        keys(QStringLiteral("\n"));
        QCOMPARE(calc->text(), QStringLiteral("8"));
        keys(QStringLiteral("2x=8\n+1\n"));
    }

    void operators()
    {
        keys(QStringLiteral("5+*2"));
        QCOMPARE(calc->text(), QStringLiteral("5×2"));
        calc->clear();
        keys(QStringLiteral("*5"));
        QCOMPARE(calc->text(), QStringLiteral("5"));
        keys(QStringLiteral("*-+3"));
        QCOMPARE(calc->text(), QStringLiteral("5+3"));
    }

    void parenthesesKey()
    {
        for (const char *key : {"(", "2", "+", "3", ")", "×", "("}) {
            if (*key == '(' || *key == ')') {
                calc->select(calc->cursor(), calc->cursor());
                calc->parenthesis();
            } else {
                press(QString::fromUtf8(key));
            }
        }
        QCOMPARE(calc->text(), QStringLiteral("(2+3)×("));
    }

    void negate()
    {
        const auto toggle = [&] { calc->select(calc->cursor(), calc->cursor()); calc->negate(); };
        keys(QStringLiteral("5"));
        toggle();
        QCOMPARE(calc->text(), QStringLiteral("−5"));
        toggle();
        QCOMPARE(calc->text(), QStringLiteral("5"));
        keys(QStringLiteral("*1234"));
        toggle();
        QCOMPARE(calc->text(), QStringLiteral("5×(−1.234"));
        toggle();
        QCOMPARE(calc->text(), QStringLiteral("5×1.234"));
    }

    void editing()
    {
        press(QStringLiteral("sin("));
        press(QStringLiteral("⁻¹"));
        calc->undo();
        QCOMPARE(calc->text(), QStringLiteral("sin("));
        calc->select(4, 4);
        calc->backspace();
        QCOMPARE(calc->text(), QString());
        keys(QStringLiteral("123"));
        calc->select(0, 2);
        calc->insert(QStringLiteral("9"));
        QCOMPARE(calc->text(), QStringLiteral("93"));
        calc->edited(QStringLiteral("93*2"), 4);
        QCOMPARE(calc->text(), QStringLiteral("93×2"));
        calc->equals();
        calc->undo();
        QCOMPARE(calc->text(), QStringLiteral("93×2"));
        QVERIFY(!calc->finished());
    }

    void memory()
    {
        calc->useMemory(QStringLiteral("MC"));
        keys(QStringLiteral("1/3"));
        for (int i = 0; i < 3; ++i)
            calc->useMemory(QStringLiteral("M+"));
        QCOMPARE(calc->memory(), QStringLiteral("1"));
        calc->clear();
        keys(QStringLiteral("0,5"));
        calc->useMemory(QStringLiteral("M-"));
        QCOMPARE(calc->memory(), QStringLiteral("0,5"));
        calc->clear();
        keys(QStringLiteral("2*"));
        calc->select(calc->cursor(), calc->cursor());
        calc->useMemory(QStringLiteral("MR"));
        keys(QStringLiteral("\n"));
        QCOMPARE(calc->text(), QStringLiteral("1"));
        calc->useMemory(QStringLiteral("MC"));
        QCOMPARE(calc->memory(), QString());
    }

    void history()
    {
        calc->clearHistory();
        keys(QStringLiteral("2+2\n"));
        calc->clear();
        keys(QStringLiteral("1500*2\n"));
        QCOMPARE(calc->history().size(), 2);
        QCOMPARE(calc->history().first().toMap()[QStringLiteral("result")].toString(), QStringLiteral("3.000"));
        calc->setSeparators(QStringLiteral("point"));
        QCOMPARE(calc->history().first().toMap()[QStringLiteral("text")].toString(), QStringLiteral("1,500×2"));
        const QVariantList saved = calc->history();
        calc.reset(); // closed and opened again
        calc = std::make_unique<Calc>();
        QCOMPARE(calc->history(), saved);
        calc->recall(1);
        QCOMPARE(calc->text(), QStringLiteral("2+2"));
        calc->forget(0);
        QCOMPARE(calc->history().size(), 1);
    }

    void integers_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<int>("base");
        QTest::addColumn<int>("bits");
        QTest::addColumn<bool>("isSigned");
        QTest::addColumn<QString>("result");
        const auto row = [](const char *text, int base, int bits, bool isSigned, const char *result) {
            QTest::addRow("%s/%d/%d/%d", text, base, bits, isSigned) << QString::fromUtf8(text) << base << bits << isSigned << QString::fromUtf8(result);
        };
        row("FF AND 0F", 16, 64, true, "F");
        row("A AND F", 16, 64, true, "A");
        row("F0 OR 0F", 16, 64, true, "FF");
        row("FF XOR 0F", 16, 64, true, "F0");
        row("NOT 0", 16, 16, true, "FFFF");
        row("NOT 0", 10, 16, true, "−1");
        row("NOT 0", 10, 16, false, "65535");
        row("F NAND F", 16, 8, true, "F0");
        row("1 NOR 2", 10, 8, false, "252");
        row("127+1", 10, 8, true, "−128");
        row("255+1", 10, 8, false, "0");
        row("−128÷−1", 10, 8, true, "−128");
        row("9223372036854775807+1", 10, 64, true, "−9223372036854775808");
        row("18446744073709551615", 10, 64, false, "18446744073709551615");
        row("−7÷2", 10, 32, true, "−3");
        row("−7 MOD 2", 10, 32, true, "−1");
        row("1 << 4", 10, 32, true, "16");
        row("1 << 64", 10, 64, true, "0");
        row("−16 >> 2", 10, 32, true, "−4");
        row("F0 >> 4", 16, 8, false, "F");
        row("80 >> 4", 16, 8, true, "F8");
        row("1+2 << 1", 10, 32, true, "6");
        row("1 OR 6 AND 4", 10, 32, true, "5");
        row("2+3×4", 10, 32, true, "14");
        row("(2+3)×4", 10, 32, true, "20");
        row("(2+3", 10, 32, true, "5");
        row("1010 XOR 11", 2, 8, true, "1001");
        row("17+1", 8, 8, true, "20");
        row("5÷0", 10, 32, true, "zero");
        row("256", 10, 8, true, "large");
        row("2+", 10, 8, true, "syntax");
        row("12", 2, 8, true, "syntax");
        row("1 2", 10, 8, true, "syntax");
        row(")", 10, 8, true, "syntax");
    }
    void integers()
    {
        QFETCH(QString, text);
        QFETCH(int, base);
        QFETCH(int, bits);
        QFETCH(bool, isSigned);
        QFETCH(QString, result);
        Programmer::Error error;
        const Programmer::Word word{bits, isSigned};
        const auto value = Programmer::evaluate(text, base, word, &error);
        const QString names[] = {QString(), QStringLiteral("syntax"), QStringLiteral("zero"), QStringLiteral("large")};
        QCOMPARE(value ? Programmer::format(*value, base, word) : names[int(error)], result);
    }
    void integersDontOverflowTheStack()
    {
        Programmer::Error error;
        QVERIFY(!Programmer::evaluate(QString(100000, QLatin1Char('(')), 10, {}, &error));
        QVERIFY(!Programmer::evaluate(QString(100000, QChar(0x2212)), 10, {}, &error));
    }

    void programmer()
    {
        calc->setMode(QStringLiteral("programmer"));
        calc->setBits(32);
        calc->setSigned(true);
        calc->setBase(16);
        keys(QStringLiteral("ffg&0f")); // g is no digit
        QCOMPARE(calc->text(), QStringLiteral("FF AND 0F"));
        QCOMPARE(calc->preview(), QStringLiteral("F"));
        QCOMPARE(calc->bases()[QStringLiteral("2")].toString(), QStringLiteral("1111"));
        calc->setBase(10);
        QCOMPARE(calc->text(), QStringLiteral("255 AND 15"));
        calc->select(calc->cursor(), calc->cursor());
        for (int i = 0; i < 2; ++i)
            calc->backspace();
        QCOMPARE(calc->text(), QStringLiteral("255 AND "));
        calc->backspace();
        QCOMPARE(calc->text(), QStringLiteral("255"));
        calc->toggleBit(0);
        QCOMPARE(calc->text(), QStringLiteral("254"));
        calc->toggleBit(31);
        QCOMPARE(calc->text(), QStringLiteral("−2.147.483.394"));
        calc->setBase(16);
        QCOMPARE(calc->text(), QStringLiteral("8000\u202f00FE"));
        calc->setBits(8);
        QCOMPARE(calc->bitString(), QStringLiteral("11111110"));
        calc->setBase(10);
        calc->clear();
        keys(QStringLiteral("100+100\n"));
        QCOMPARE(calc->text(), QStringLiteral("−56"));
        calc->setBase(16);
        QCOMPARE(calc->text(), QStringLiteral("C8"));
        calc->setBase(10);
        calc->setMode(QStringLiteral("basic"));
    }

    void everyUnitConverts()
    {
        calc->setMode(QStringLiteral("converter"));
        for (int c = 0; c < unitCategories().size(); ++c) {
            const auto &category = unitCategories()[c];
            calc->setCategory(c);
            QCOMPARE(calc->category(), c);
            for (int u = 0; u < category.units.size(); ++u) {
                // there and back again
                calc->setFrom(u);
                calc->setTo(u == 0 ? 1 : 0);
                calc->clear();
                keys(QStringLiteral("7"));
                calc->equals();
                const QByteArray name = QByteArray(category.id) + ' ' + category.units[u].symbol;
                QVERIFY2(!calc->preview().isEmpty(), name + ": " + calc->error().toUtf8());
                const QString there = calc->preview();
                calc->swapUnits();
                calc->clear();
                calc->paste(there);
                calc->equals();
                const double back = calc->preview().remove(QLatin1Char('.')).replace(QLatin1Char(','), QLatin1Char('.')).toDouble();
                QVERIFY2(qAbs(back - 7) < (c == 0 ? 0.1 : 1e-6), name + " " + there.toUtf8() + " " + calc->preview().toUtf8());
            }
        }
    }

    void valuesWithUnitsDontConvert()
    {
        calc->setMode(QStringLiteral("converter"));
        calc->setCategory(0);
        for (const char *value : {"5eur", "3 kg", "x"}) {
            calc->clear();
            keys(QString::fromUtf8(value));
            calc->equals();
            QCOMPARE(calc->preview(), QString());
            QVERIFY(!calc->error().isEmpty());
        }
        calc->clear();
        keys(QStringLiteral("0"));
        calc->equals();
        QCOMPARE(calc->preview(), QStringLiteral("0"));
    }

    void conversions_data()
    {
        QTest::addColumn<int>("category");
        QTest::addColumn<QString>("from");
        QTest::addColumn<QString>("to");
        QTest::addColumn<QString>("value");
        QTest::addColumn<QString>("result");
        const auto row = [](int category, const char *from, const char *to, const char *value, const char *result) {
            QTest::addRow("%s %s", value, from) << category << QString::fromUtf8(from) << QString::fromUtf8(to) << QString::fromUtf8(value) << QString::fromUtf8(result);
        };
        row(1, "ft", "cm", "5", "152,4");
        row(3, "°C", "°F", "100", "212");
        row(3, "°F", "°C", "-40", "−40");
        row(3, "°C", "K", "0", "273,15");
        row(2, "@", "kg", "2", "30");
        row(7, "km/L", "L/100 km", "10", "10");
        row(7, "km/L", "L/100 km", "20", "5");
        row(8, "min", "h", "90", "1,5");
        row(9, "GiB", "MB", "1", "1.073,741824");
        row(9, "MB", "Mbit", "100", "800");
        row(11, "cv", "W", "1", "735,49875");
        row(13, "rev", "°", "2", "720");
        row(1, "m", "cm", "1+0,5", "150");
        row(1, "m", "cm", "0", "0");
    }
    void conversions()
    {
        QFETCH(int, category);
        QFETCH(QString, from);
        QFETCH(QString, to);
        QFETCH(QString, value);
        QFETCH(QString, result);
        calc->setMode(QStringLiteral("converter"));
        calc->setCategory(category);
        const auto find = [&](const QString &symbol) {
            const QVariantList units = calc->units();
            for (int i = 0; i < units.size(); ++i)
                if (units[i].toMap()[QStringLiteral("symbol")] == symbol)
                    return i;
            return -1;
        };
        calc->setFrom(find(from));
        calc->setTo(find(to));
        keys(value);
        calc->equals();
        QCOMPARE(calc->preview(), result);
    }
};

QTEST_MAIN(TestCalc)
#include "tst_calc.moc"
