// SPDX-License-Identifier: GPL-3.0-or-later
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QTranslator>

// The same names as in the applications menu, for languages the rest isn't translated to.
static QString applicationName()
{
    QFile file(QStringLiteral(":/names.txt"));
    if (!file.open(QIODevice::ReadOnly))
        return QStringLiteral("Calculator");
    QHash<QString, QString> names;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        names.insert(line.section(QLatin1Char('='), 0, 0), line.section(QLatin1Char('='), 1));
    }
    for (QString language : QLocale().uiLanguages(QLocale::TagSeparator::Underscore)) {
        if (language == QLatin1String("C") || language.startsWith(QLatin1String("en")))
            break;
        for (; !language.isEmpty(); language = language.section(QLatin1Char('_'), 0, -2))
            if (names.contains(language))
                return names.value(language);
    }
    return QStringLiteral("Calculator");
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("vitro-calculator"));
    app.setApplicationVersion(QStringLiteral(APP_VERSION));
    app.setDesktopFileName(QStringLiteral(APP_ID));
    app.setApplicationDisplayName(applicationName());
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral(APP_ID), QIcon(QStringLiteral(":/icon.svg"))));

    QTranslator translator;
    if (translator.load(QLocale(), QStringLiteral("vitro-calculator"), QStringLiteral("_"), QStringLiteral(":/i18n")))
        app.installTranslator(&translator);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("VitroCalculator", "Main");
    return app.exec();
}
