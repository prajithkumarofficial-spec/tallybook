#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "cli.h"
#include "filepicker.h"
#include "theme.h"
#include "translator.h"

namespace {

class FakeFilePicker : public FilePicker {
public:
    QString nextOpenPath;
    QString nextSavePath;
    QString lastTitle;

    void openFile(const QString &title, const QStringList &, Callback callback) override {
        lastTitle = title;
        if (callback)
            callback(nextOpenPath);
    }

    void saveFile(const QString &title, const QString &, const QStringList &, Callback callback) override {
        lastTitle = title;
        if (callback)
            callback(nextSavePath);
    }
};

} // namespace

class TallyBookTests : public QObject {
    Q_OBJECT

private slots:
    void parsesNaturalAndMathInputs()
    {
        const QDate anchor(2026, 12, 4);

        // Automatic sorting is turned off: plain descriptions stay untagged unless #tag or manual tag is chosen.
        const auto coffee = Backend::parseInput("14.50 coffee", anchor);
        QVERIFY(coffee.valid);
        QCOMPARE(coffee.cents, 1450);
        QCOMPARE(coffee.note, QString("coffee"));
        QCOMPARE(coffee.category, QString(""));
        QCOMPARE(coffee.date, anchor);

        const auto trailing = Backend::parseInput("morning metro 3.25", anchor);
        QVERIFY(trailing.valid);
        QCOMPARE(trailing.cents, 325);
        QCOMPARE(trailing.note, QString("morning metro"));
        QCOMPARE(trailing.category, QString(""));

        const auto manualForced = Backend::parseInput("14.50 coffee", anchor, "food");
        QVERIFY(manualForced.valid);
        QCOMPARE(manualForced.category, QString("food"));

        const auto mathSplit = Backend::parseInput("45/3 dinner #leisure @yesterday", anchor);
        QVERIFY(mathSplit.valid);
        QCOMPARE(mathSplit.cents, 1500);
        QCOMPARE(mathSplit.note, QString("dinner"));
        QCOMPARE(mathSplit.category, QString("leisure"));
        QCOMPARE(mathSplit.date, QDate::currentDate().addDays(-1));

        const auto mathSpaces = Backend::parseInput("12.50 + 3.50 cafe", anchor);
        QVERIFY(mathSpaces.valid);
        QCOMPARE(mathSpaces.cents, 1600);
        QCOMPARE(mathSpaces.note, QString("cafe"));

        const auto parenMath = Backend::parseInput("(24 + 6) * 2 team lunch", anchor);
        QVERIFY(parenMath.valid);
        QCOMPARE(parenMath.cents, 6000);
        QCOMPARE(parenMath.note, QString("team lunch"));

        const auto trailingMath = Backend::parseInput("team dinner 12.50 + 3.50", anchor);
        QVERIFY(trailingMath.valid);
        QCOMPARE(trailingMath.cents, 1600);
        QCOMPARE(trailingMath.note, QString("team dinner"));

        const auto commaDecimal = Backend::parseInput("₹12,50 chai", anchor);
        QVERIFY(commaDecimal.valid);
        QCOMPARE(commaDecimal.cents, 1250);
        QCOMPARE(commaDecimal.note, QString("chai"));

        const auto disambiguated = Backend::parseInput("5 guys burger 18.50", anchor);
        QVERIFY(disambiguated.valid);
        QCOMPARE(disambiguated.cents, 1850);
        QCOMPARE(disambiguated.note, QString("5 guys burger"));

        // German comma decimals do not auto-sort without an explicit tag.
        const auto germanBakery = Backend::parseInput("4,50 Bäckerei", anchor);
        QVERIFY(germanBakery.valid);
        QCOMPARE(germanBakery.cents, 450);
        QCOMPARE(germanBakery.note, QString("Bäckerei"));
        QCOMPARE(germanBakery.category, QString(""));

        const auto germanTagAndDate = Backend::parseInput("18,90 Apotheke #gesundheit @gestern", anchor);
        QVERIFY(germanTagAndDate.valid);
        QCOMPARE(germanTagAndDate.cents, 1890);
        QCOMPARE(germanTagAndDate.note, QString("Apotheke"));
        QCOMPARE(germanTagAndDate.category, QString("health"));
        QCOMPARE(germanTagAndDate.date, QDate::currentDate().addDays(-1));

        const auto invalid = Backend::parseInput("only words", anchor);
        QVERIFY(!invalid.valid);
    }

    void computesDailyWeeklyAndMonthlySums()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("expenses.json"));

        // Dec 4, 2026 is a Friday; Mon..Sun of that week is Nov 30 .. Dec 6, 2026.
        QVERIFY(backend.addExpense(1000, "Coffee", "food", "2026-12-04"));
        QVERIFY(backend.addExpense(2500, "Lunch", "food", "2026-12-04"));
        QVERIFY(backend.addExpense(1500, "Train", "transport", "2026-12-02"));
        QVERIFY(backend.addExpense(3000, "Groceries", "food", "2026-11-30")); // Same week, previous month
        QVERIFY(backend.addExpense(5000, "Rent share", "home", "2026-12-10")); // Same month, next week
        QVERIFY(backend.addExpense(4000, "Last week", "other", "2026-11-26")); // Previous week

        backend.selectDate("2026-12-04");
        QCOMPARE(backend.daySumCents(), 3500);
        QCOMPARE(backend.dayCount(), 2);
        QCOMPARE(backend.weekSumCents(), 8000); // 1000 + 2500 + 1500 + 3000
        QCOMPARE(backend.weekCount(), 4);
        QCOMPARE(backend.prevWeekSumCents(), 4000);
        QCOMPARE(backend.monthSumCents(), 10000); // 1000 + 2500 + 1500 + 5000 (Nov 30 excluded)
        QCOMPARE(backend.monthCount(), 4);
        QCOMPARE(backend.prevMonthSumCents(), 7000); // Nov 30 (3000) + Nov 26 (4000)
        QCOMPARE(backend.weekDailySeries().size(), 7);
        QCOMPARE(backend.monthCalendarCells().size(), 35);

        // Switching to Sunday week start excludes Nov 30? No, Nov 30 is Monday, still in Nov 29..Dec 5.
        // Test Nov 29 (Sunday): belongs to Dec 4's week only if weekStartsSunday is true.
        QVERIFY(backend.addExpense(700, "Sunday snack", "food", "2026-11-29"));
        QCOMPARE(backend.weekSumCents(), 8000);
        backend.updateSettings("$", 2, "", true);
        QCOMPARE(backend.weekSumCents(), 8700);
    }

    void managesCustomTagsAndPersists()
    {
        QTemporaryDir dir;
        const QString file = dir.filePath("tags.json");
        {
            Backend backend(file);
            // Default starter tags keep the usual 6 categories and omit "Other".
            QCOMPARE(backend.categories().size(), 6);
            QVERIFY(backend.resolveTag("other").isEmpty());

            // Add a custom tag "Things", log with #things, then edit & remove tags.
            QVERIFY(backend.addTag("Things", "orange"));
            QVERIFY(!backend.addTag("things", "blue")); // duplicate name rejected
            QCOMPARE(backend.categories().size(), 7);
            QVERIFY(backend.addQuickExpense("24.00 desk lamp #things"));
            QCOMPARE(backend.rawExpenses().first().category, QString("things"));

            QVERIFY(backend.updateTag("things", "Gear & Things", "cyan"));
            QCOMPARE(backend.categoryLabel("things"), QString("Gear & Things"));
            QCOMPARE(backend.categoryColorKey("things"), QString("cyan"));

            // Deleting a tag removes it from the list and leaves affected expenses untagged.
            QVERIFY(backend.deleteTag("things"));
            QCOMPARE(backend.categories().size(), 6);
            QCOMPARE(backend.rawExpenses().first().category, QString(""));

            // Deleting a built-in tag also persists across reload.
            QVERIFY(backend.deleteTag("leisure"));
            QCOMPARE(backend.categories().size(), 5);
        }

        Backend reloaded(file);
        QCOMPARE(reloaded.categories().size(), 5);
        QVERIFY(reloaded.resolveTag("leisure").isEmpty());
        QCOMPARE(reloaded.rawExpenses().first().category, QString(""));
    }

    void editsDeletesUndosRedosAndPersists()
    {
        QTemporaryDir dir;
        const QString file = dir.filePath("expenses.json");
        {
            Backend backend(file);
            backend.selectDate("2026-12-04");
            QVERIFY(backend.addQuickExpense("12.00 espresso"));
            QCOMPARE(backend.daySumCents(), 1200);
            const QString id = backend.rawExpenses().first().id;

            QVERIFY(backend.parseAndUpdateExpense(id, "15.50", "double espresso", "food", "2026-12-04"));
            QCOMPARE(backend.daySumCents(), 1550);

            QVERIFY(backend.deleteExpense(id));
            QCOMPARE(backend.daySumCents(), 0);
            QVERIFY(backend.canUndo());

            backend.undo();
            QCOMPARE(backend.daySumCents(), 1550);
            backend.undo();
            QCOMPARE(backend.daySumCents(), 1200);
            backend.redo();
            QCOMPARE(backend.daySumCents(), 1550);
        }

        // Reload fresh instance from disk
        Backend reloaded(file);
        reloaded.selectDate("2026-12-04");
        QCOMPARE(reloaded.daySumCents(), 1550);
        QCOMPARE(reloaded.rawExpenses().first().note, QString("double espresso"));
    }

    void exportsAndImportsViaInjectedPortalPicker()
    {
        QTemporaryDir dir;
        const QString csvPath = dir.filePath("export.csv");

        auto picker1 = std::make_unique<FakeFilePicker>();
        picker1->nextSavePath = csvPath;
        Backend source(dir.filePath("a.json"), std::move(picker1));
        QVERIFY(source.addExpense(1450, "Coffee, \"Large\"", "food", "2026-12-04"));
        QVERIFY(source.addExpense(2200, "Metro card", "transport", "2026-12-03"));
        source.setScope("all");
        source.exportCsvViaPortal();
        QVERIFY(QFile::exists(csvPath));

        auto picker2 = std::make_unique<FakeFilePicker>();
        picker2->nextOpenPath = csvPath;
        Backend target(dir.filePath("b.json"), std::move(picker2));
        target.importViaPortal();
        target.selectDate("2026-12-04");
        QCOMPARE(target.totalCount(), 2);
        QCOMPARE(target.daySumCents(), 1450);
        QCOMPARE(target.weekSumCents(), 3650);
        QCOMPARE(target.rawExpenses().first().note, QString("Coffee, \"Large\""));
    }

    void themeFallsBackReadsPaletteAndFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        Theme fallback(dir.path());
        QCOMPARE(fallback.accent(), QString("#FFD60A"));
        QCOMPARE(fallback.accentForeground(), QString("black"));

        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml",
              "mode = \"dark\"\naccent = \"#112233\"\ngreen = \"#a3be8c\"\n");
        Theme palette(dir.path());
        QCOMPARE(palette.accent(), QString("#112233"));
        QCOMPARE(palette.accentForeground(), QString("white"));
        QCOMPARE(palette.green(), QString("#a3be8c"));

        const QString response = dir.filePath("response.json");
        const QString command = dir.filePath("hyprctl");
        write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n");
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        write(response, "{\"int\":0}");

        Theme rounded(dir.path(), nullptr, command);
        QCOMPARE(rounded.radius(), 0);
        write(response, "{\"int\":6}");
        QTRY_COMPARE(rounded.radius(), 6);
    }

    void themeFollowsOmarchyWindowOpacityAndGlassyLive()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml",
              "mode = \"dark\"\naccent = \"#7fbbb3\"\nbackground = \"#2d353b\"\n"
              "dark_background = \"#21272c\"\ndarker_background = \"#181d20\"\n"
              "lighter_background = \"#343f44\"\nforeground = \"#d3c6aa\"\n"
              "light_foreground = \"#9da9a0\"\ndark_foreground = \"#4f585e\"\n");

        Theme theme(dir.path());
        QCOMPARE(theme.transparencyMode(), QString("transparent"));
        QVERIFY(!theme.isGlassy());
        QCOMPARE(theme.windowSurface().alpha(), 255);
        QCOMPARE(theme.panelSurface().alpha(), 255);
        QCOMPARE(theme.elevatedSurface().alpha(), 255);
        QCOMPARE(theme.mutedForeground(), QColor("#4f585e"));

        // Toggling Glassy Windows on live updates translucency & contrast without restart.
        QDir(dir.path()).mkpath("toggles/hypr");
        const QString glassyToggle = dir.path() + "/toggles/hypr/window-glassy.lua";
        const QString opaqueToggle = dir.path() + "/toggles/hypr/window-opaque.lua";
        write(glassyToggle, "o.window(\".*\", { opacity = \"0.75 0.75\" })\n");
        QTRY_COMPARE(theme.transparencyMode(), QString("glassy"));
        QVERIFY(theme.isGlassy());
        QVERIFY(theme.windowSurface().alpha() < 255);
        QVERIFY(theme.windowTopSheen().alpha() < 255);
        QVERIFY(theme.panelSurface().alpha() < 255);
        QVERIFY(theme.elevatedSurface().alpha() < 255);
        QVERIFY(theme.insetSurface().alpha() < 255);
        QVERIFY(theme.rowSurface().alpha() < 255);
        QVERIFY(theme.dialogSurface().alpha() < 255);
        QVERIFY(theme.mutedForeground() != QColor("#4f585e"));

        // Light themes keep clear legibility in glassy mode too.
        write(dir.path() + "/theme/colors.toml",
              "mode = \"light\"\naccent = \"#1e66f5\"\nbackground = \"#eff1f5\"\n"
              "dark_background = \"#e6e9ef\"\ndarker_background = \"#dce0e8\"\n"
              "lighter_background = \"#ffffff\"\nforeground = \"#4c4f69\"\n"
              "light_foreground = \"#5c5f77\"\ndark_foreground = \"#8c8fa1\"\n");
        QTRY_VERIFY(theme.isLight());
        QVERIFY(theme.isGlassy());
        QVERIFY(theme.surfaceOpacity() > 0.6);
        QVERIFY(theme.windowSurface().alpha() < 255);

        // Switching from Glassy -> Opaque -> Transparent restores solid surfaces.
        QFile::remove(glassyToggle);
        write(opaqueToggle, "o.window({ tag = \"transparent-window\" }, { opacity = \"1 1\" })\n");
        QTRY_COMPARE(theme.transparencyMode(), QString("opaque"));
        QVERIFY(!theme.isGlassy());
        QCOMPARE(theme.windowSurface().alpha(), 255);
        QCOMPARE(theme.panelSurface().alpha(), 255);

        QFile::remove(opaqueToggle);
        QTRY_COMPARE(theme.transparencyMode(), QString("transparent"));
        QVERIFY(!theme.isGlassy());
        QCOMPARE(theme.windowSurface().alpha(), 255);
    }

    void translatorFollowsOmarchyLanguageAndPlurals()
    {
        QTemporaryDir dir;
        Translator fallback(dir.path() + "/language", dir.path());
        QCOMPARE(fallback.language(), QString("en"));
        QVERIFY(fallback.translate("Main", "Save").isNull());

        write(dir.path() + "/language", "pt-BR\n");
        write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Cancel": "Cancelar"})");
        write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})");

        Translator ptbr(dir.path() + "/language", dir.path());
        QCOMPARE(ptbr.language(), QString("pt-BR"));
        QCOMPARE(ptbr.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(ptbr.translate("Main", "Cancel"), QString("Cancelar"));

        write(dir.path() + "/language", "da\n");
        write(dir.path() + "/da.json",
              R"({"%n expenses": {"one": "%n udgift", "other": "%n udgifter"}})");
        Translator da(dir.path() + "/language", dir.path());
        QCOMPARE(da.translate("Main", "%n expenses", nullptr, 1), QString("%n udgift"));
        QCOMPARE(da.translate("Main", "%n expenses", nullptr, 4), QString("%n udgifter"));
        QCOMPARE(Translator::pluralCategory("ar", 2), QString("two"));
        QCOMPARE(Translator::pluralCategory("ja", 5), QString("other"));
        QLocale::setDefault(QLocale("en-US"));
    }

    void cliSubcommandsWorkHeadless()
    {
        QTemporaryDir dir;
        const QString dataFile = dir.filePath("cli.json");
        const QString skillFile = dir.filePath("skills/tallybook/SKILL.md");

        QCOMPARE(runCliCommand({"tallybook", "add", "18.50 coffee", "--date", "2026-12-04", "--json"}, dataFile), 0);
        QCOMPARE(runCliCommand({"tallybook", "add", "31.50 dinner", "--date", "2026-12-02", "--json"}, dataFile), 0);
        QCOMPARE(runCliCommand({"tallybook", "summary", "--date", "2026-12-04", "--json"}, dataFile), 0);
        QCOMPARE(runCliCommand({"tallybook", "list", "--period", "week", "--date", "2026-12-04", "--json"}, dataFile), 0);
        QCOMPARE(runCliCommand({"tallybook", "export", dir.filePath("out.csv"), "--json"}, dataFile), 0);
        QVERIFY(QFile::exists(dir.filePath("out.csv")));
        QCOMPARE(runCliCommand({"tallybook", "export", dir.filePath("out.md"), "--json"}, dataFile), 0);
        QVERIFY(QFile::exists(dir.filePath("out.md")));
        QCOMPARE(runCliCommand({"tallybook", "skill", "install", "--json"}, dataFile, skillFile), 0);
        QVERIFY(QFile::exists(skillFile));
        QCOMPARE(runCliCommand({"tallybook", "add", "invalid"}, dataFile), 1);
        QVERIFY(Backend::defaultDataFilePath().endsWith("/tallybook/expenses.json"));
        QVERIFY(Backend::defaultReadableDir().endsWith("/TallyBook"));
    }

    void mirrorsToMarkdownAndRecoversFromJsonLoss()
    {
        QTemporaryDir dir;
        const QString jsonPath = dir.filePath("expenses.json");
        const QString csvPath = dir.filePath("expenses.csv");
        const QString mdPath = dir.filePath("expenses.md");

        {
            Backend backend(jsonPath);
            backend.updateSettings("₹", 2, "2000", false, "en");
            QVERIFY(backend.addTag("Gear", "orange"));
            QVERIFY(backend.addExpense(12500, "Keyboard | Switch", "gear", "2026-12-03"));
            QVERIFY(backend.addExpense(4000, "Lassi", "food", "2026-12-04"));

            // Only the single Markdown ledger is written automatically (no automatic CSV file).
            QVERIFY(!QFile::exists(csvPath));
            QVERIFY(QFile::exists(mdPath));

            QFile mdFile(mdPath);
            QVERIFY(mdFile.open(QIODevice::ReadOnly));
            const QString mdText = QString::fromUtf8(mdFile.readAll());
            QVERIFY(mdText.contains("# TallyBook Expenses"));
            QVERIFY(mdText.contains("## Monthly Summary"));
            QVERIFY(mdText.contains("## Weekly Summary"));
            QVERIFY(mdText.contains("## Category Breakdown"));
            QVERIFY(mdText.contains("## Daily Expenses"));
            QVERIFY(mdText.contains("2026-11-30 .. 2026-12-06"));
            QVERIFY(mdText.contains("Keyboard \\| Switch"));
            QVERIFY(mdText.contains("Lassi"));
            QVERIFY(mdText.contains(QChar(0x2588)));

            // Deleting an expense also updates Markdown immediately.
            const QString lassiId = backend.rawExpenses().last().id;
            QVERIFY(backend.deleteExpense(lassiId));
            QFile mdAfterDelete(mdPath);
            QVERIFY(mdAfterDelete.open(QIODevice::ReadOnly));
            QVERIFY(!QString::fromUtf8(mdAfterDelete.readAll()).contains("Lassi"));

            backend.undo();
            QFile mdAfterUndo(mdPath);
            QVERIFY(mdAfterUndo.open(QIODevice::ReadOnly));
            QVERIFY(QString::fromUtf8(mdAfterUndo.readAll()).contains("Lassi"));
        }

        // Case 1: Primary JSON file deleted -> recovers expenses, custom tag, and currency from Markdown.
        QVERIFY(QFile::remove(jsonPath));
        {
            Backend recovered(jsonPath);
            QCOMPARE(recovered.totalCount(), 2);
            QCOMPARE(recovered.currencySymbol(), QString("₹"));
            QVERIFY(!recovered.resolveTag("gear").isEmpty());
            recovered.selectDate("2026-12-03");
            QCOMPARE(recovered.daySumCents(), 12500);
            QCOMPARE(recovered.rawExpenses().first().note, QString("Lassi"));
            QVERIFY(QFile::exists(jsonPath));
        }

        // Case 2: Primary JSON file corrupted -> preserves .corrupt backup and recovers from Markdown.
        write(jsonPath, "{broken json!!!");
        {
            Backend recovered(jsonPath);
            QCOMPARE(recovered.totalCount(), 2);
            QVERIFY(QDir(dir.path()).entryList({"expenses.json.corrupt.*"}, QDir::Files).size() == 1);
        }

        // Case 3: Importing a Markdown ledger via importFromFile works too.
        Backend target(dir.filePath("import_target.json"));
        QCOMPARE(target.importFromFile(mdPath), 2);
        QCOMPARE(target.totalCount(), 2);
    }

    void qmlLoadsAndRendersCleanlyOffscreen()
    {
        QTemporaryDir dir;
        QQuickStyle::setStyle("Material");
        QQuickWindow::setDefaultAlphaBuffer(true);

        Translator translator(dir.path() + "/language");
        Theme theme(dir.path());
        Backend backend(dir.filePath("ui.json"));
        QVERIFY(backend.addExpense(450, "Morning espresso", "food", "2026-12-04"));
        QVERIFY(backend.addExpense(1850, "Lunch bowl", "food", "2026-12-04"));
        QVERIFY(backend.addExpense(3400, "Metro pass", "transport", "2026-12-02"));
        backend.selectDate("2026-12-04");

        QQmlApplicationEngine engine;
        QObject::connect(&backend, &Backend::languageChanged, &translator, &Translator::setLanguageOverride);
        QObject::connect(&translator, &Translator::changed, &backend, &Backend::refreshLocale);
        QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
        engine.rootContext()->setContextProperty("translator", &translator);
        engine.rootContext()->setContextProperty("theme", &theme);
        engine.rootContext()->setContextProperty("backend", &backend);
        engine.load(QUrl("qrc:/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());

        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window != nullptr);
        QTest::qWait(80);

        // Exercise typing directly into the focused quick-entry bar and pressing Return.
        for (const QChar ch : QString("12.50 + 2.50 pastry")) {
            QKeyEvent press(QEvent::KeyPress, 0, Qt::NoModifier, QString(ch));
            QKeyEvent release(QEvent::KeyRelease, 0, Qt::NoModifier, QString(ch));
            QCoreApplication::sendEvent(window, &press);
            QCoreApplication::sendEvent(window, &release);
        }
        QTest::keyClick(window, Qt::Key_Return);
        QTest::qWait(40);
        QCOMPARE(backend.daySumCents(), 3800);
        QCOMPARE(backend.weekSumCents(), 7200);
        QCOMPARE(backend.monthSumCents(), 7200);
        // Without picking a tag pill, quick entry must stay untagged (manual sorting).
        QCOMPARE(backend.rawExpenses().last().category, QString(""));

        // Switch live to German via Settings backend and verify translations + locale formatting.
        QCoreApplication::installTranslator(&translator);
        backend.updateSettings("€", 2, "600", false, "de");
        QTest::qWait(40);
        QCOMPARE(translator.language(), QString("de"));
        QCOMPARE(backend.appLanguage(), QString("de"));
        QCOMPARE(backend.categoryLabel("food"), QString("Essen"));
        QCOMPARE(backend.formatEditableNumber(125050), QString("1250,50"));
        QCOMPARE(backend.statusMessage(), QString("Einstellungen gespeichert"));

        // Switch back live to English and verify persistence across reload.
        backend.updateSettings("$", 2, "600", false, "en");
        QTest::qWait(40);
        QCOMPARE(translator.language(), QString("en"));
        QCOMPARE(backend.categoryLabel("food"), QString("Food"));
        QCOMPARE(backend.formatEditableNumber(125050), QString("1250.50"));

        backend.updateSettings("€", 2, "600", false, "de");
        Backend reloaded(dir.filePath("ui.json"));
        QCOMPARE(reloaded.appLanguage(), QString("de"));
        QCoreApplication::removeTranslator(&translator);
        QLocale::setDefault(QLocale("en-US"));

        const QImage grab = window->grabWindow();
        QVERIFY(!grab.isNull());
        QVERIFY(grab.width() >= 900);
        QCOMPARE(qAlpha(grab.pixel(2, 2)), 255);

        // Enabling Glassy Windows live transitions the Qt Quick backing surface to translucent RGBA.
        QDir(dir.path()).mkpath("toggles/hypr");
        write(dir.path() + "/toggles/hypr/window-glassy.lua", "o.window(\".*\", { opacity = \"0.75 0.75\" })\n");
        QTRY_VERIFY(theme.isGlassy());
        QTest::qWait(40);
        const QImage glassyGrab = window->grabWindow();
        QVERIFY(!glassyGrab.isNull());
        QVERIFY(qAlpha(glassyGrab.pixel(2, 2)) < 255);
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(TallyBookTests)
#include "tallybook_tests.moc"
