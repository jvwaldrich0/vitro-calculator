// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine.h"
#include "programmer.h"
#include "text.h"

#include <QObject>
#include <QSettings>
#include <QThread>
#include <QTimer>
#include <QVariant>
#include <QtQmlIntegration/qqmlintegration.h>
#include <atomic>

// Everything the window shows and does, except for how it looks.
class Calc : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(QString text READ text NOTIFY textChanged)
    Q_PROPERTY(int cursor READ cursor NOTIFY textChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY textChanged)
    Q_PROPERTY(QString previous READ previous NOTIFY textChanged)
    Q_PROPERTY(QString preview READ preview NOTIFY previewChanged)
    Q_PROPERTY(QString error READ error NOTIFY previewChanged)
    Q_PROPERTY(QString point READ point NOTIFY separatorsChanged)
    Q_PROPERTY(QString separators READ separators WRITE setSeparators NOTIFY separatorsChanged)
    Q_PROPERTY(QString angle READ angle WRITE setAngle NOTIFY angleChanged)
    Q_PROPERTY(QString memory READ memory NOTIFY memoryChanged)
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
    Q_PROPERTY(bool historyOpen READ historyOpen WRITE setHistoryOpen NOTIFY historyOpenChanged)

    Q_PROPERTY(int base READ base WRITE setBase NOTIFY wordChanged)
    Q_PROPERTY(int bits READ bits WRITE setBits NOTIFY wordChanged)
    Q_PROPERTY(bool isSigned READ isSigned WRITE setSigned NOTIFY wordChanged)
    Q_PROPERTY(QVariantMap bases READ bases NOTIFY previewChanged)
    Q_PROPERTY(QString bitString READ bitString NOTIFY previewChanged)

    Q_PROPERTY(QVariantList categories READ categories CONSTANT)
    Q_PROPERTY(int category READ category WRITE setCategory NOTIFY unitsChanged)
    Q_PROPERTY(QVariantList units READ units NOTIFY unitsChanged)
    Q_PROPERTY(int from READ from WRITE setFrom NOTIFY unitsChanged)
    Q_PROPERTY(int to READ to WRITE setTo NOTIFY unitsChanged)
    Q_PROPERTY(QString ratesDate READ ratesDate NOTIFY ratesChanged)
    Q_PROPERTY(QString ratesState READ ratesState NOTIFY ratesChanged)

public:
    explicit Calc(QObject *parent = nullptr);
    ~Calc() override;

    QString mode() const { return m_mode; }
    void setMode(const QString &mode);
    QString text() const { return m_text; }
    int cursor() const { return m_cursor; }
    bool finished() const { return m_finished; }
    QString previous() const { return m_previous; }
    QString preview() const { return m_preview; }
    QString error() const { return m_error; }
    QString point() const { return m_format.point; }
    QString separators() const { return m_separators; }
    void setSeparators(const QString &choice);
    QString angle() const { return m_angle; }
    void setAngle(const QString &angle);
    QString memory() const { return m_memory; }
    QVariantList history() const { return m_history; }
    bool historyOpen() const { return m_historyOpen; }
    void setHistoryOpen(bool open);

    int base() const { return m_base; }
    void setBase(int base);
    int bits() const { return m_word.bits; }
    void setBits(int bits);
    bool isSigned() const { return m_word.isSigned; }
    void setSigned(bool isSigned);
    QVariantMap bases() const { return m_bases; }
    QString bitString() const { return m_bitString; }

    QVariantList categories() const;
    int category() const { return m_category; }
    void setCategory(int category);
    QVariantList units() const;
    int from() const { return m_from; }
    void setFrom(int unit);
    int to() const { return m_to; }
    void setTo(int unit);
    QString ratesDate() const;
    QString ratesState() const { return m_ratesState; }

    // What the field has selected; the next change replaces it.
    Q_INVOKABLE void select(int start, int end);
    // Text of a key of the keypad, or one character typed.
    Q_INVOKABLE void insert(const QString &token);
    // A key of the keyboard; false if the field should deal with it.
    Q_INVOKABLE bool type(int key, const QString &text);
    // The field changed by itself (dead keys, input methods, cut).
    Q_INVOKABLE void edited(const QString &text, int cursor);
    Q_INVOKABLE void paste(const QString &text);
    Q_INVOKABLE void backspace(bool forward = false);
    Q_INVOKABLE void parenthesis();
    Q_INVOKABLE void negate();
    Q_INVOKABLE void random();
    Q_INVOKABLE void clear();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void equals();
    Q_INVOKABLE void copy(const QString &text = {});
    Q_INVOKABLE void pasteClipboard();
    // MC, MR, M+ or M-
    Q_INVOKABLE void useMemory(const QString &key);
    Q_INVOKABLE void toggleBit(int bit);
    Q_INVOKABLE void swapUnits();
    Q_INVOKABLE void updateRates();
    Q_INVOKABLE void recall(int entry);
    Q_INVOKABLE void forget(int entry);
    Q_INVOKABLE void clearHistory();

Q_SIGNALS:
    void modeChanged();
    void textChanged();
    void previewChanged();
    void separatorsChanged();
    void angleChanged();
    void memoryChanged();
    void historyChanged();
    void historyOpenChanged();
    void wordChanged();
    void unitsChanged();
    void ratesChanged();
    // the keypad lights this key up
    void typed(const QString &token);

private:
    struct State {
        QString text, previous, shown;
        int cursor = 0;
        bool finished = false;
    };

    bool programmer() const { return m_mode == QLatin1String("programmer"); }
    bool converter() const { return m_mode == QLatin1String("converter"); }
    QString grouped(const QString &text) const;
    QString ungrouped(const QString &text) const;
    // plain and cursor have no separators
    void change(const QString &plain, int cursor, bool remember = true);
    void replaceSelection(const QString &token);
    void refresh();
    void show(const Engine::Result &result);
    QString forEngine(const QString &text) const;
    QString localized(const QString &engineText) const;
    QString message(Engine::Error error) const;
    static QString message(Programmer::Error error);
    Engine::Angle engineAngle() const;
    void finish(const QString &expression, const QString &result);
    void remember(const QString &expression, const QString &result);
    void saveHistory() const;
    void loadUnits();
    void saveUnits();
    template<typename F>
    auto ask(F work); // waits for the engine

    QSettings m_settings;
    QThread m_thread;
    QObject m_worker; // lives in m_thread, as the engine does
    std::unique_ptr<Engine> m_engine;
    std::atomic<int> m_latest = 0;
    std::unique_ptr<QThread> m_download;

    QString m_mode, m_separators, m_angle, m_memory;
    Text::Format m_format;
    QString m_text, m_previous, m_preview, m_error;
    QString m_shown; // the last result, which stands for its exact value
    int m_cursor = 0, m_start = 0, m_end = 0;
    bool m_finished = false;
    QList<State> m_undo;
    QVariantList m_history;
    bool m_historyOpen = false;

    int m_base = 10;
    Programmer::Word m_word;
    QVariantMap m_bases;
    QString m_bitString;
    quint64 m_value = 0;

    int m_category = 0, m_from = 0, m_to = 1;
    QDateTime m_rates;
    QString m_ratesState;
};
