// tallybook — Daily expense tracker with weekly and monthly sums for Omarchy.

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStringList>
#include <QUrl>
#include <memory>

#include "backend.h"
#include "cli.h"
#include "portalfilepicker.h"
#include "theme.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    QStringList args;
    args.reserve(argc);
    for (int i = 0; i < argc; ++i)
        args.append(QString::fromLocal8Bit(argv[i]));

    const bool gui = isGuiInvocation(args);
    if (!gui)
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QGuiApplication app(argc, argv);
    app.setApplicationName("tallybook");
    app.setApplicationVersion("0.3.0");

    if (!gui)
        return runCliCommand(args);

    // Matches the window to tallybook.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon.
    app.setDesktopFileName("tallybook");
    app.setWindowIcon(QIcon::fromTheme("tallybook"));

    QQuickStyle::setStyle("Material");
    QQuickWindow::setDefaultAlphaBuffer(true);

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    Backend backend({}, std::make_unique<PortalFilePicker>());
    if (!backend.appLanguage().isEmpty()) {
        translator.setLanguageOverride(backend.appLanguage());
        backend.refreshLocale();
    } else {
        const QString initialLang = translator.language().startsWith("de") ? QString("de") : QString("en");
        translator.setLanguageOverride(initialLang);
        backend.syncInitialLanguage(initialLang);
        backend.refreshLocale();
    }

    QQmlApplicationEngine engine;
    QObject::connect(&backend, &Backend::languageChanged, &translator, &Translator::setLanguageOverride);
    QObject::connect(&translator, &Translator::changed, &backend, &Backend::refreshLocale);
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
