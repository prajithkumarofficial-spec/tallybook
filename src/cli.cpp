#include "cli.h"
#include "backend.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QTextStream>

namespace {

void printErr(const QString &msg, bool json) {
    QTextStream err(stderr);
    if (json) {
        QJsonObject obj;
        obj["ok"] = false;
        obj["error"] = msg;
        err << QJsonDocument(obj).toJson(QJsonDocument::Compact) << "\n";
    } else {
        err << "tallybook: " << msg << "\n";
    }
}

void printHelp() {
    QTextStream out(stdout);
    out << "tallybook — Daily expense tracker for Omarchy\n\n"
        << "Usage:\n"
        << "  tallybook [open]                          Launch the graphical app\n"
        << "  tallybook add <expr> [options]            Add an expense (e.g. \"14.50 coffee\")\n"
        << "  tallybook summary [options]               Show daily, weekly, and monthly sums\n"
        << "  tallybook list [options]                  List expenses\n"
        << "  tallybook export [file.csv|file.md] [opt] Export expenses as CSV or Markdown\n"
        << "  tallybook skill install                   Install the agent skill to ~/.agents/skills/tallybook/\n\n"
        << "Options:\n"
        << "  --date YYYY-MM-DD                     Anchor date (default: today)\n"
        << "  --category <name>                     Tag name or ID (optional; manual sorting)\n"
        << "  --period <day|week|month|all>         Scope for list/export (default: week for list, all for export)\n"
        << "  --json                                Machine-readable JSON output\n"
        << "  -h, --help                            Show this help\n"
        << "  -v, --version                         Show version\n";
}

} // namespace

bool isGuiInvocation(const QStringList &args) {
    if (args.size() <= 1)
        return true;
    const QString cmd = args.at(1);
    return cmd == "open";
}

int runCliCommand(const QStringList &args, const QString &dataFilePath, const QString &skillTargetPath) {
    const QString cmd = args.size() > 1 ? args.at(1) : QString();
    const bool json = args.contains("--json");

    if (cmd == "-h" || cmd == "--help" || cmd == "help") {
        printHelp();
        return 0;
    }
    if (cmd == "-v" || cmd == "--version" || cmd == "version") {
        QTextStream out(stdout);
        out << "tallybook 0.3.0\n";
        return 0;
    }

    if (cmd == "skill") {
        const QString sub = args.size() > 2 ? args.at(2) : QString();
        if (sub != "install") {
            printErr("Usage: tallybook skill install", json);
            return 1;
        }
        QFile bundled(":/skill/SKILL.md");
        if (!bundled.open(QIODevice::ReadOnly)) {
            printErr("Bundled skill resource not found", json);
            return 1;
        }
        const QString target = skillTargetPath.isEmpty()
                                   ? QDir::homePath() + "/.agents/skills/tallybook/SKILL.md"
                                   : skillTargetPath;
        QDir().mkpath(QFileInfo(target).absolutePath());
        QSaveFile out(target);
        if (!out.open(QIODevice::WriteOnly)) {
            printErr("Cannot write skill to " + target, json);
            return 1;
        }
        out.write(bundled.readAll());
        if (!out.commit()) {
            printErr("Failed to commit skill to " + target, json);
            return 1;
        }
        if (json) {
            QJsonObject obj{{"ok", true}, {"path", target}};
            QTextStream(stdout) << QJsonDocument(obj).toJson(QJsonDocument::Compact) << "\n";
        } else {
            QTextStream(stdout) << "Installed skill to " << target << "\n";
        }
        return 0;
    }

    QDate date = QDate::currentDate();
    QString category = "auto";
    QString period;
    QStringList positionals;

    for (int i = 2; i < args.size(); ++i) {
        const QString &arg = args.at(i);
        if (arg == "--json") {
            continue;
        } else if (arg == "--date" && i + 1 < args.size()) {
            date = QDate::fromString(args.at(++i), Qt::ISODate);
            if (!date.isValid()) {
                printErr("Invalid --date; expected YYYY-MM-DD", json);
                return 1;
            }
        } else if (arg == "--category" && i + 1 < args.size()) {
            category = args.at(++i);
        } else if (arg == "--period" && i + 1 < args.size()) {
            period = args.at(++i);
        } else if (arg.startsWith('-')) {
            printErr("Unknown option: " + arg, json);
            return 1;
        } else {
            positionals.append(arg);
        }
    }

    Backend backend(dataFilePath);

    if (cmd == "add") {
        if (positionals.isEmpty()) {
            printErr("Missing expense expression (e.g. tallybook add \"14.50 coffee\")", json);
            return 1;
        }
        const QString expr = positionals.join(' ');
        const QString forced = (category == "auto") ? QString() : category;
        const ParsedExpenseInput parsed = backend.parseQuickInput(expr, date, forced);
        if (!parsed.valid) {
            printErr(parsed.error, json);
            return 1;
        }
        const QString finalNote = parsed.note.isEmpty()
                                      ? (parsed.category.isEmpty() ? QObject::tr("Expense")
                                                                   : backend.categoryLabel(parsed.category))
                                      : parsed.note;
        if (!backend.addExpense(parsed.cents, finalNote, parsed.category, parsed.date.toString(Qt::ISODate))) {
            printErr(backend.statusMessage(), json);
            return 1;
        }
        const QVariantMap summary = backend.summaryForDate(parsed.date);
        if (json) {
            QJsonObject obj;
            obj["ok"] = true;
            obj["added"] = QJsonObject{
                {"date", parsed.date.toString(Qt::ISODate)},
                {"cents", parsed.cents},
                {"formattedAmount", backend.formatAmount(parsed.cents)},
                {"category", parsed.category},
                {"note", finalNote}
            };
            obj["summary"] = QJsonObject::fromVariantMap(summary);
            QTextStream(stdout) << QJsonDocument(obj).toJson(QJsonDocument::Compact) << "\n";
        } else {
            QTextStream out(stdout);
            const QString catShown = parsed.category.isEmpty() ? QString("untagged") : parsed.category;
            out << "Added " << backend.formatAmount(parsed.cents) << " · " << finalNote
                << " (" << catShown << " on " << parsed.date.toString(Qt::ISODate) << ")\n"
                << "Day: " << summary.value("daySumFormatted").toString()
                << " | Week: " << summary.value("weekSumFormatted").toString()
                << " | Month: " << summary.value("monthSumFormatted").toString() << "\n";
        }
        return 0;
    }

    if (cmd == "summary") {
        const QVariantMap summary = backend.summaryForDate(date);
        if (json) {
            QJsonObject obj = QJsonObject::fromVariantMap(summary);
            obj["ok"] = true;
            QTextStream(stdout) << QJsonDocument(obj).toJson(QJsonDocument::Compact) << "\n";
        } else {
            QTextStream out(stdout);
            out << "Date:  " << summary.value("date").toString() << "\n"
                << "Day:   " << summary.value("daySumFormatted").toString()
                << " (" << summary.value("dayCount").toInt() << ")\n"
                << "Week:  " << summary.value("weekSumFormatted").toString()
                << " (" << summary.value("weekStart").toString() << " .. "
                << summary.value("weekEnd").toString() << ", " << summary.value("weekCount").toInt() << ")\n"
                << "Month: " << summary.value("monthSumFormatted").toString()
                << " (" << summary.value("month").toString() << ", " << summary.value("monthCount").toInt() << ")\n";
        }
        return 0;
    }

    if (cmd == "list") {
        const QString scope = period.isEmpty() ? "week" : period;
        if (!QStringList{"day", "week", "month", "all"}.contains(scope)) {
            printErr("Invalid --period; expected day, week, month, or all", json);
            return 1;
        }
        const QVariantList items = backend.listForScope(scope, date);
        if (json) {
            QJsonArray arr;
            for (const auto &v : items)
                arr.append(QJsonObject::fromVariantMap(v.toMap()));
            QJsonObject obj{{"ok", true}, {"period", scope}, {"expenses", arr}};
            QTextStream(stdout) << QJsonDocument(obj).toJson(QJsonDocument::Compact) << "\n";
        } else {
            QTextStream out(stdout);
            for (const auto &v : items) {
                const QVariantMap m = v.toMap();
                const QString cat = m.value("category").toString();
                out << m.value("date").toString() << "  "
                    << m.value("formattedAmount").toString().rightJustified(10) << "  "
                    << "[" << (cat.isEmpty() ? QString("untagged") : cat) << "] "
                    << m.value("note").toString() << "\n";
            }
        }
        return 0;
    }

    if (cmd == "export") {
        const QString scope = period.isEmpty() ? "all" : period;
        if (!QStringList{"day", "week", "month", "all"}.contains(scope)) {
            printErr("Invalid --period; expected day, week, month, or all", json);
            return 1;
        }
        backend.selectDate(date.toString(Qt::ISODate));
        if (positionals.isEmpty()) {
            const QString csv = backend.exportCsvString(scope);
            if (json) {
                QJsonObject obj{{"ok", true}, {"csv", csv}};
                QTextStream(stdout) << QJsonDocument(obj).toJson(QJsonDocument::Compact) << "\n";
            } else {
                QTextStream(stdout) << csv;
            }
            return 0;
        }
        const QString target = positionals.first();
        const bool isMd = target.endsWith(".md", Qt::CaseInsensitive) ||
                          target.endsWith(".markdown", Qt::CaseInsensitive);
        QString err;
        const bool ok = isMd ? backend.exportMarkdownToFile(target, scope, &err)
                             : backend.exportCsvToFile(target, scope, &err);
        if (!ok) {
            printErr(err, json);
            return 1;
        }
        if (json) {
            QJsonObject obj{{"ok", true}, {"path", target}, {"period", scope}};
            QTextStream(stdout) << QJsonDocument(obj).toJson(QJsonDocument::Compact) << "\n";
        } else {
            QTextStream(stdout) << "Exported " << target << "\n";
        }
        return 0;
    }

    printErr("Unknown command: " + cmd + " (try tallybook --help)", json);
    return 1;
}
