#include "backend.h"
#include "filepicker.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QMap>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>
#include <QUuid>
#include <algorithm>
#include <cmath>

namespace {

// Ensures QT_TRANSLATE_NOOP keeps default tag labels extractable by lupdate/i18n checks.
const char *kDefaultTagLabels[] = {
    QT_TRANSLATE_NOOP("Backend", "Food"),
    QT_TRANSLATE_NOOP("Backend", "Transit"),
    QT_TRANSLATE_NOOP("Backend", "Home"),
    QT_TRANSLATE_NOOP("Backend", "Shop"),
    QT_TRANSLATE_NOOP("Backend", "Health"),
    QT_TRANSLATE_NOOP("Backend", "Leisure")
};

QString normalizeAliasSlug(const QString &s) {
    QString out = s.trimmed().toLower();
    out.replace(' ', '-');
    return out;
}

QString builtInAliasForToken(const QString &token) {
    const QString t = token.trimmed().toLower();
    if (t == "food" || t == "drink" || t == "drinks" || t == "groceries" || t == "eat" ||
        t == "essen" || t == "lebensmittel" || t == "nahrung" || t == "trinken")
        return "food";
    if (t == "transport" || t == "transit" || t == "travel" || t == "commute" || t == "car" ||
        t == "verkehr" || t == "fahrt" || t == "bahn" || t == "öpnv" || t == "auto")
        return "transport";
    if (t == "home" || t == "bills" || t == "bill" || t == "rent" || t == "utilities" ||
        t == "wohnen" || t == "miete" || t == "zuhause" || t == "nebenkosten" || t == "rechnung")
        return "home";
    if (t == "shopping" || t == "shop" || t == "gear" || t == "einkauf" || t == "einkaufen")
        return "shopping";
    if (t == "health" || t == "med" || t == "medical" || t == "gym" ||
        t == "gesundheit" || t == "apotheke" || t == "arzt" || t == "medizin")
        return "health";
    if (t == "leisure" || t == "fun" || t == "entertainment" || t == "media" ||
        t == "freizeit" || t == "spaß" || t == "spass" || t == "kultur" || t == "urlaub")
        return "leisure";
    return {};
}

// Recursive-descent arithmetic evaluator supporting +, -, *, /, parentheses,
// optional currency markers, and decimal dots/commas without eval().
class MathParser {
public:
    explicit MathParser(QString input) : m_s(std::move(input)) {}

    bool parse(double *valueOut) {
        m_pos = 0;
        if (m_s.isEmpty())
            return false;
        double v = 0;
        if (!parseExpr(&v))
            return false;
        skipSpaces();
        if (m_pos != m_s.size() || !std::isfinite(v))
            return false;
        *valueOut = v;
        return true;
    }

private:
    void skipSpaces() {
        while (m_pos < m_s.size() && m_s.at(m_pos).isSpace())
            ++m_pos;
    }

    bool parseExpr(double *out) {
        if (!parseTerm(out))
            return false;
        while (true) {
            skipSpaces();
            if (m_pos < m_s.size() && (m_s.at(m_pos) == '+' || m_s.at(m_pos) == '-')) {
                const QChar op = m_s.at(m_pos++);
                double rhs = 0;
                if (!parseTerm(&rhs))
                    return false;
                *out = (op == '+') ? (*out + rhs) : (*out - rhs);
            } else {
                break;
            }
        }
        return true;
    }

    bool parseTerm(double *out) {
        if (!parseFactor(out))
            return false;
        while (true) {
            skipSpaces();
            if (m_pos < m_s.size() && (m_s.at(m_pos) == '*' || m_s.at(m_pos) == '/')) {
                const QChar op = m_s.at(m_pos++);
                double rhs = 0;
                if (!parseFactor(&rhs))
                    return false;
                if (op == '/') {
                    if (std::abs(rhs) < 1e-9)
                        return false;
                    *out /= rhs;
                } else {
                    *out *= rhs;
                }
            } else {
                break;
            }
        }
        return true;
    }

    bool parseFactor(double *out) {
        skipSpaces();
        if (m_pos < m_s.size() && m_s.at(m_pos) == '+') {
            ++m_pos;
            return parseFactor(out);
        }
        if (m_pos < m_s.size() && m_s.at(m_pos) == '-') {
            ++m_pos;
            if (!parseFactor(out))
                return false;
            *out = -(*out);
            return true;
        }
        if (m_pos < m_s.size() && m_s.at(m_pos) == '(') {
            ++m_pos;
            if (!parseExpr(out))
                return false;
            skipSpaces();
            if (m_pos >= m_s.size() || m_s.at(m_pos) != ')')
                return false;
            ++m_pos;
            return true;
        }
        return parseNumber(out);
    }

    bool parseNumber(double *out) {
        skipSpaces();
        const int start = m_pos;
        bool hasDigit = false;
        while (m_pos < m_s.size()) {
            const QChar ch = m_s.at(m_pos);
            if (ch.isDigit()) {
                hasDigit = true;
                ++m_pos;
            } else if (ch == '.' || ch == ',') {
                ++m_pos;
            } else {
                break;
            }
        }
        if (!hasDigit)
            return false;

        QString num = m_s.mid(start, m_pos - start);
        const int dots = num.count('.');
        const int commas = num.count(',');
        if (dots > 0 && commas > 0) {
            if (num.lastIndexOf('.') > num.lastIndexOf(',')) {
                num.remove(',');
            } else {
                num.remove('.');
                num.replace(',', '.');
            }
        } else if (commas == 1 && dots == 0) {
            const int after = num.size() - num.indexOf(',') - 1;
            if (after == 3)
                num.remove(',');
            else
                num.replace(',', '.');
        } else if (commas > 1) {
            num.remove(',');
        }

        bool ok = false;
        const double val = num.toDouble(&ok);
        if (!ok)
            return false;
        *out = val;
        return true;
    }

    QString m_s;
    int m_pos = 0;
};

QString stripCurrencySymbols(QString s) {
    static const QRegularExpression prefix(
        R"re(^[\s$€£¥₹₩]+|\b(USD|EUR|GBP|INR|JPY|CHF|CAD|AUD)\b)re",
        QRegularExpression::CaseInsensitiveOption);
    s.remove(prefix);
    return s.trimmed();
}

bool looksDecimalOrMath(const QString &token) {
    return token.contains('.') || token.contains(',') || token.contains('+') || token.contains('-') ||
           token.contains('*') || token.contains('/') ||
           token.contains(QRegularExpression(R"re([$€£¥₹₩])re"));
}

QDate resolveDateTag(const QString &tag, const QDate &anchor) {
    const QString lower = tag.toLower();
    if (lower == "today" || lower == "tod" || lower == "heute")
        return QDate::currentDate();
    if (lower == "yesterday" || lower == "yest" || lower == "gestern")
        return QDate::currentDate().addDays(-1);
    if (lower == "tomorrow" || lower == "tom" || lower == "morgen")
        return QDate::currentDate().addDays(1);

    const QDate iso = QDate::fromString(tag, Qt::ISODate);
    if (iso.isValid())
        return iso;

    static const QHash<QString, int> weekdays = {
        {"mon", 1}, {"monday", 1}, {"mo", 1}, {"montag", 1},
        {"tue", 2}, {"tuesday", 2}, {"di", 2}, {"dienstag", 2},
        {"wed", 3}, {"wednesday", 3}, {"mi", 3}, {"mittwoch", 3},
        {"thu", 4}, {"thursday", 4}, {"do", 4}, {"donnerstag", 4},
        {"fri", 5}, {"friday", 5}, {"fr", 5}, {"freitag", 5},
        {"sat", 6}, {"saturday", 6}, {"sa", 6}, {"samstag", 6},
        {"sun", 7}, {"sunday", 7}, {"so", 7}, {"sonntag", 7}
    };
    if (weekdays.contains(lower)) {
        const int target = weekdays.value(lower);
        QDate d = anchor;
        for (int i = 0; i < 7; ++i) {
            if (d.dayOfWeek() == target)
                return d;
            d = d.addDays(-1);
        }
    }
    return {};
}

QString csvEscape(const QString &value) {
    QString out = value;
    out.replace('"', "\"\"");
    return '"' + out + '"';
}

QStringList parseCsvLine(const QString &line) {
    QStringList fields;
    QString current;
    bool inQuotes = false;
    for (int i = 0; i < line.size(); ++i) {
        const QChar ch = line.at(i);
        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line.at(i + 1) == '"') {
                    current.append('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current.append(ch);
            }
        } else {
            if (ch == '"') {
                inQuotes = true;
            } else if (ch == ',') {
                fields.append(current);
                current.clear();
            } else {
                current.append(ch);
            }
        }
    }
    fields.append(current);
    return fields;
}

QString markdownCellEscape(QString value) {
    value.replace('\r', ' ');
    value.replace('\n', ' ');
    value.replace('|', "\\|");
    return value.trimmed();
}

QStringList splitMarkdownRow(const QString &line) {
    QString s = line.trimmed();
    if (s.startsWith('|'))
        s.remove(0, 1);
    if (s.endsWith('|') && !s.endsWith("\\|"))
        s.chop(1);

    QStringList cols;
    QString current;
    for (int i = 0; i < s.size(); ++i) {
        const QChar ch = s.at(i);
        if (ch == '\\' && i + 1 < s.size() && s.at(i + 1) == '|') {
            current.append('|');
            ++i;
        } else if (ch == '|') {
            cols.append(current.trimmed());
            current.clear();
        } else {
            current.append(ch);
        }
    }
    cols.append(current.trimmed());
    return cols;
}

bool isMarkdownSeparatorRow(const QStringList &cols) {
    if (cols.isEmpty())
        return false;
    static const QRegularExpression sepRe(R"re(^:?-{3,}:?$)re");
    for (const QString &c : cols) {
        if (!sepRe.match(c.trimmed()).hasMatch())
            return false;
    }
    return true;
}

QString makeAsciiBar(qint64 value, qint64 maxValue, int width = 12) {
    if (value <= 0 || maxValue <= 0)
        return QString(width, QChar(0x2591));
    int filled = static_cast<int>(std::llround((static_cast<double>(value) / static_cast<double>(maxValue)) * width));
    filled = qBound(1, filled, width);
    return QString(filled, QChar(0x2588)) + QString(width - filled, QChar(0x2591));
}

bool writeTextAtomically(const QString &filePath, const QByteArray &bytes, QString *errorOut) {
    const QString dirPath = QFileInfo(filePath).absolutePath();
    if (!QDir().mkpath(dirPath)) {
        if (errorOut)
            *errorOut = Backend::tr("Could not create data folder %1").arg(dirPath);
        return false;
    }
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        if (errorOut)
            *errorOut = Backend::tr("Cannot write %1").arg(filePath);
        return false;
    }
    file.write(bytes);
    if (!file.commit()) {
        if (errorOut)
            *errorOut = Backend::tr("Failed to save %1").arg(filePath);
        return false;
    }
    return true;
}

} // namespace

Backend::Backend(const QString &dataFilePath, std::unique_ptr<FilePicker> filePicker, QObject *parent)
    : QObject(parent),
      m_dataFilePath(dataFilePath.isEmpty() ? defaultDataFilePath() : dataFilePath),
      m_filePicker(std::move(filePicker)),
      m_tags(defaultTags()) {
    Q_UNUSED(kDefaultTagLabels);
    if (dataFilePath.isEmpty()) {
        m_readableDir = defaultReadableDir();
        m_readableBaseName = "expenses";
        // Preserve existing user ledgers when upgrading from legacy `tally` data paths.
        if (!QFile::exists(m_dataFilePath)) {
            const QString legacyJson =
                QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/tally/expenses.json";
            if (QFile::exists(legacyJson)) {
                QDir().mkpath(QFileInfo(m_dataFilePath).absolutePath());
                QFile::copy(legacyJson, m_dataFilePath);
            }
        }
    } else {
        const QFileInfo fi(m_dataFilePath);
        m_readableDir = fi.absolutePath();
        m_readableBaseName = fi.completeBaseName().isEmpty() ? QString("expenses") : fi.completeBaseName();
    }
    loadFromDisk();
    rebuildDerived();
}

Backend::~Backend() = default;

QString Backend::defaultDataFilePath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/tallybook/expenses.json";
}

QString Backend::defaultReadableDir() {
    QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (docs.isEmpty())
        docs = QDir::homePath() + "/Documents";
    return docs + "/TallyBook";
}

QString Backend::markdownBackupPath() const {
    return m_readableDir + "/" + m_readableBaseName + ".md";
}

QVector<TagDef> Backend::defaultTags() {
    return {
        {"food", "Food", "green", false},
        {"transport", "Transit", "cyan", false},
        {"home", "Home", "blue", false},
        {"shopping", "Shop", "magenta", false},
        {"health", "Health", "orange", false},
        {"leisure", "Leisure", "yellow", false}
    };
}

QString Backend::selectedDateLabel() const {
    const QDate today = QDate::currentDate();
    const QLocale loc;
    const QString formatted = loc.toString(m_selectedDate, QLocale::ShortFormat);
    const QString shortPattern = tr("ddd, MMM d");
    if (m_selectedDate == today)
        return tr("Today · %1").arg(loc.toString(m_selectedDate, shortPattern));
    if (m_selectedDate == today.addDays(-1))
        return tr("Yesterday · %1").arg(loc.toString(m_selectedDate, shortPattern));
    if (m_selectedDate.year() == today.year())
        return loc.toString(m_selectedDate, shortPattern);
    return formatted;
}

void Backend::setScope(const QString &scope) {
    const QStringList allowed = {"day", "week", "month", "all"};
    if (!allowed.contains(scope) || scope == m_scope)
        return;
    m_scope = scope;
    rebuildDerived();
    emit stateChanged();
}

void Backend::setBreakdownScope(const QString &scope) {
    const QStringList allowed = {"day", "week", "month"};
    if (!allowed.contains(scope) || scope == m_breakdownScope)
        return;
    m_breakdownScope = scope;
    rebuildDerived();
    emit stateChanged();
}

void Backend::setSearchQuery(const QString &query) {
    if (query == m_searchQuery)
        return;
    m_searchQuery = query;
    rebuildDerived();
    emit stateChanged();
}

QDate Backend::weekStartFor(const QDate &date) const {
    if (m_weekStartsSunday) {
        const int offset = date.dayOfWeek() % 7;
        return date.addDays(-offset);
    }
    return date.addDays(-(date.dayOfWeek() - 1));
}

QDate Backend::weekEndFor(const QDate &date) const {
    return weekStartFor(date).addDays(6);
}

qint64 Backend::sumRange(const QDate &from, const QDate &to, int *countOut) const {
    qint64 sum = 0;
    int count = 0;
    for (const auto &e : m_expenses) {
        if (e.date >= from && e.date <= to) {
            sum += e.cents;
            ++count;
        }
    }
    if (countOut)
        *countOut = count;
    return sum;
}

qint64 Backend::todaySumCents() const {
    const QDate today = QDate::currentDate();
    return sumRange(today, today);
}

qint64 Backend::daySumCents() const {
    return sumRange(m_selectedDate, m_selectedDate);
}

int Backend::dayCount() const {
    int count = 0;
    sumRange(m_selectedDate, m_selectedDate, &count);
    return count;
}

qint64 Backend::weekSumCents() const {
    return sumRange(weekStartFor(m_selectedDate), weekEndFor(m_selectedDate));
}

int Backend::weekCount() const {
    int count = 0;
    sumRange(weekStartFor(m_selectedDate), weekEndFor(m_selectedDate), &count);
    return count;
}

qint64 Backend::prevWeekSumCents() const {
    const QDate start = weekStartFor(m_selectedDate).addDays(-7);
    return sumRange(start, start.addDays(6));
}

QString Backend::weekRangeLabel() const {
    const QDate start = weekStartFor(m_selectedDate);
    const QDate end = start.addDays(6);
    const QLocale loc;
    const QString pattern = tr("MMM d");
    if (start.month() == end.month() && pattern == "MMM d")
        return QString("%1 – %2").arg(loc.toString(start, pattern), loc.toString(end, "d"));
    return QString("%1 – %2").arg(loc.toString(start, pattern), loc.toString(end, pattern));
}

qint64 Backend::monthSumCents() const {
    const QDate start(m_selectedDate.year(), m_selectedDate.month(), 1);
    const QDate end(m_selectedDate.year(), m_selectedDate.month(), m_selectedDate.daysInMonth());
    return sumRange(start, end);
}

int Backend::monthCount() const {
    int count = 0;
    const QDate start(m_selectedDate.year(), m_selectedDate.month(), 1);
    const QDate end(m_selectedDate.year(), m_selectedDate.month(), m_selectedDate.daysInMonth());
    sumRange(start, end, &count);
    return count;
}

qint64 Backend::prevMonthSumCents() const {
    const QDate prev = QDate(m_selectedDate.year(), m_selectedDate.month(), 1).addMonths(-1);
    const QDate end(prev.year(), prev.month(), prev.daysInMonth());
    return sumRange(prev, end);
}

QString Backend::monthLabel() const {
    const QLocale loc;
    const QDate today = QDate::currentDate();
    if (m_selectedDate.year() == today.year())
        return loc.toString(m_selectedDate, "MMMM");
    return loc.toString(m_selectedDate, "MMMM yyyy");
}

qint64 Backend::monthDailyAvgCents() const {
    const QDate today = QDate::currentDate();
    const qint64 sum = monthSumCents();
    if (sum == 0)
        return 0;
    int days = m_selectedDate.daysInMonth();
    if (m_selectedDate.year() == today.year() && m_selectedDate.month() == today.month())
        days = qMax(1, today.day());
    else if (QDate(m_selectedDate.year(), m_selectedDate.month(), 1) > QDate(today.year(), today.month(), 1))
        return 0;
    return std::llround(static_cast<double>(sum) / days);
}

qint64 Backend::monthProjectedCents() const {
    const QDate today = QDate::currentDate();
    if (m_selectedDate.year() == today.year() && m_selectedDate.month() == today.month()) {
        const qint64 avg = monthDailyAvgCents();
        return avg * m_selectedDate.daysInMonth();
    }
    return monthSumCents();
}

int Backend::remainingMonthDays() const {
    const QDate today = QDate::currentDate();
    if (m_selectedDate.year() == today.year() && m_selectedDate.month() == today.month())
        return qMax(1, m_selectedDate.daysInMonth() - today.day() + 1);
    return m_selectedDate.daysInMonth();
}

QString Backend::tagDisplayName(const TagDef &tag) const {
    if (tag.customName)
        return tag.name;
    return tr(tag.name.toUtf8().constData());
}

QVariantList Backend::categories() const {
    QVariantList list;
    for (const auto &tag : m_tags) {
        QVariantMap item;
        item["id"] = tag.id;
        item["label"] = tagDisplayName(tag);
        item["colorKey"] = tag.colorKey;
        item["customName"] = tag.customName;
        list.append(item);
    }
    return list;
}

QStringList Backend::tagColors() const {
    return {"green", "cyan", "blue", "magenta", "orange", "yellow", "red", "accent"};
}

QString Backend::categoryLabel(const QString &categoryId) const {
    if (categoryId.isEmpty())
        return tr("Untagged");
    for (const auto &tag : m_tags) {
        if (tag.id == categoryId)
            return tagDisplayName(tag);
    }
    return tr("Untagged");
}

QString Backend::categoryColorKey(const QString &categoryId) const {
    if (categoryId.isEmpty())
        return "muted";
    for (const auto &tag : m_tags) {
        if (tag.id == categoryId)
            return tag.colorKey;
    }
    return "muted";
}

QString Backend::formatNumber(qint64 cents) const {
    const QLocale loc;
    const double major = static_cast<double>(cents) / 100.0;
    return loc.toString(major, 'f', m_currencyDecimals);
}

QString Backend::formatEditableNumber(qint64 cents) const {
    QLocale loc;
    loc.setNumberOptions(loc.numberOptions() | QLocale::OmitGroupSeparator);
    const double major = static_cast<double>(cents) / 100.0;
    return loc.toString(major, 'f', m_currencyDecimals);
}

QString Backend::formatAmount(qint64 cents) const {
    const bool negative = cents < 0;
    const qint64 absCents = negative ? -cents : cents;
    const QString num = formatNumber(absCents);
    const QString sym = m_currencySymbol.isEmpty() ? QString("$") : m_currencySymbol;
    const QString joined = (sym.size() > 1 && !sym.at(0).isSymbol()) ? (sym + " " + num) : (sym + num);
    return negative ? ("-" + joined) : joined;
}

QString Backend::resolveTagInList(const QString &token, const QVector<TagDef> &tags) {
    const QString clean = token.trimmed();
    if (clean.isEmpty())
        return {};

    const QString slug = normalizeAliasSlug(clean);
    for (const auto &tag : tags) {
        if (tag.id.compare(clean, Qt::CaseInsensitive) == 0)
            return tag.id;
        if (tag.name.compare(clean, Qt::CaseInsensitive) == 0 || normalizeAliasSlug(tag.name) == slug)
            return tag.id;
        const QString translated = QCoreApplication::translate("Backend", tag.name.toUtf8().constData());
        if (!translated.isEmpty() &&
            (translated.compare(clean, Qt::CaseInsensitive) == 0 || normalizeAliasSlug(translated) == slug))
            return tag.id;
    }

    // Match built-in aliases only if the corresponding tag ID still exists in tags.
    const QString alias = builtInAliasForToken(clean);
    if (!alias.isEmpty()) {
        for (const auto &tag : tags) {
            if (tag.id == alias)
                return tag.id;
        }
    }
    return {};
}

QString Backend::resolveTag(const QString &token) const {
    return resolveTagInList(token, m_tags);
}

bool Backend::evaluateAmountExpression(const QString &expr, qint64 *centsOut) {
    const QString cleaned = stripCurrencySymbols(expr);
    if (cleaned.isEmpty())
        return false;
    MathParser parser(cleaned);
    double val = 0;
    if (!parser.parse(&val) || val <= 0.0 || val > 100000000.0)
        return false;
    const qint64 cents = std::llround(val * 100.0);
    if (cents <= 0)
        return false;
    if (centsOut)
        *centsOut = cents;
    return true;
}

ParsedExpenseInput Backend::parseInput(const QString &raw, const QDate &defaultDate,
                                       const QString &forcedCategory,
                                       const QVector<TagDef> &tags) {
    ParsedExpenseInput result;
    result.date = defaultDate.isValid() ? defaultDate : QDate::currentDate();

    QString working = raw.trimmed();
    if (working.isEmpty()) {
        result.error = tr("Enter an amount, e.g. 14.50 coffee");
        return result;
    }

    // Extract explicit #tag and @date tokens anywhere in the string.
    QString explicitCategory;
    const QStringList rawTokens = working.split(QRegularExpression(R"re(\s+)re"), Qt::SkipEmptyParts);
    QStringList tokens;
    for (const QString &tok : rawTokens) {
        if (tok.startsWith('#') && tok.size() > 1) {
            const QString tagId = resolveTagInList(tok.mid(1), tags);
            if (!tagId.isEmpty()) {
                explicitCategory = tagId;
                result.categoryExplicit = true;
                continue;
            }
        }
        if (tok.startsWith('@') && tok.size() > 1) {
            const QDate d = resolveDateTag(tok.mid(1), result.date);
            if (d.isValid()) {
                result.date = d;
                result.dateExplicit = true;
                continue;
            }
        }
        tokens.append(tok);
    }

    if (tokens.isEmpty()) {
        result.error = tr("Missing amount");
        return result;
    }

    // Try evaluating the entire remaining string first (e.g. "12.50 + 3.50" or "45/3").
    qint64 wholeCents = 0;
    if (evaluateAmountExpression(tokens.join(' '), &wholeCents)) {
        result.valid = true;
        result.cents = wholeCents;
        result.note.clear();
    } else {
        auto isMathToken = [](const QString &tok) {
            static const QRegularExpression mathRe(R"re(^[0-9.,+*/()$€£¥₹₩-]+$)re");
            return mathRe.match(tok).hasMatch();
        };

        int bestLeadLen = 0;
        qint64 leadCents = 0;
        for (int len = 1; len <= tokens.size(); ++len) {
            if (!isMathToken(tokens.at(len - 1)))
                break;
            const QString candidate = tokens.mid(0, len).join(' ');
            qint64 c = 0;
            if (evaluateAmountExpression(candidate, &c)) {
                bestLeadLen = len;
                leadCents = c;
            }
        }

        int bestTrailLen = 0;
        qint64 trailCents = 0;
        for (int len = 1; len <= tokens.size(); ++len) {
            if (!isMathToken(tokens.at(tokens.size() - len)))
                break;
            const QString candidate = tokens.mid(tokens.size() - len, len).join(' ');
            qint64 c = 0;
            if (evaluateAmountExpression(candidate, &c)) {
                bestTrailLen = len;
                trailCents = c;
            }
        }

        bool chooseLead = false;
        if (bestLeadLen > 0 && bestTrailLen == 0) {
            chooseLead = true;
        } else if (bestTrailLen > 0 && bestLeadLen == 0) {
            chooseLead = false;
        } else if (bestLeadLen > 0 && bestTrailLen > 0) {
            const QString leadStr = tokens.mid(0, bestLeadLen).join(' ');
            const QString trailStr = tokens.mid(tokens.size() - bestTrailLen, bestTrailLen).join(' ');
            if (looksDecimalOrMath(trailStr) && !looksDecimalOrMath(leadStr))
                chooseLead = false;
            else
                chooseLead = true;
        } else {
            result.error = tr("Add a valid amount (e.g. 12.50 or 45/3)");
            return result;
        }

        if (chooseLead) {
            result.valid = true;
            result.cents = leadCents;
            result.note = tokens.mid(bestLeadLen).join(' ').trimmed();
        } else {
            result.valid = true;
            result.cents = trailCents;
            result.note = tokens.mid(0, tokens.size() - bestTrailLen).join(' ').trimmed();
        }
    }

    // Manual sorting only: never auto-guess from keywords.
    if (!explicitCategory.isEmpty()) {
        result.category = explicitCategory;
    } else if (!forcedCategory.isEmpty() && forcedCategory != "auto") {
        result.category = resolveTagInList(forcedCategory, tags);
    } else {
        result.category.clear();
    }

    return result;
}

ParsedExpenseInput Backend::parseQuickInput(const QString &raw, const QDate &defaultDate,
                                            const QString &forcedCategory) const {
    return parseInput(raw, defaultDate, forcedCategory, m_tags);
}

QVariantMap Backend::previewInput(const QString &text, const QString &forcedCategory) const {
    const ParsedExpenseInput parsed = parseQuickInput(text, m_selectedDate, forcedCategory);
    QVariantMap out;
    out["valid"] = parsed.valid;
    out["cents"] = parsed.cents;
    out["formattedAmount"] = parsed.valid ? formatAmount(parsed.cents) : QString();
    out["note"] = parsed.note;
    out["fallbackNote"] = parsed.note.isEmpty()
                              ? (parsed.category.isEmpty() ? tr("Expense") : categoryLabel(parsed.category))
                              : parsed.note;
    out["category"] = parsed.category;
    out["categoryLabel"] = parsed.category.isEmpty() ? QString() : categoryLabel(parsed.category);
    out["dateIso"] = parsed.date.toString(Qt::ISODate);
    out["dateExplicit"] = parsed.dateExplicit;
    out["error"] = parsed.error;
    return out;
}

bool Backend::addQuickExpense(const QString &text, const QString &forcedCategory) {
    const ParsedExpenseInput parsed = parseQuickInput(text, m_selectedDate, forcedCategory);
    if (!parsed.valid) {
        setStatus(parsed.error, true);
        return false;
    }
    const QString finalNote = parsed.note.isEmpty()
                                  ? (parsed.category.isEmpty() ? tr("Expense") : categoryLabel(parsed.category))
                                  : parsed.note;
    return addExpense(parsed.cents, finalNote, parsed.category, parsed.date.toString(Qt::ISODate));
}

bool Backend::addExpense(qint64 cents, const QString &note, const QString &category, const QString &dateIso) {
    if (cents <= 0) {
        setStatus(tr("Amount must be greater than zero"), true);
        return false;
    }
    const QDate date = dateIso.isEmpty() ? m_selectedDate : QDate::fromString(dateIso, Qt::ISODate);
    if (!date.isValid()) {
        setStatus(tr("Invalid date"), true);
        return false;
    }

    const QString finalCat = category.trimmed().isEmpty() ? QString() : resolveTag(category);
    const QString cleanNote = note.trimmed().isEmpty()
                                  ? (finalCat.isEmpty() ? tr("Expense") : categoryLabel(finalCat))
                                  : note.trimmed();

    Expense item;
    item.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    item.date = date;
    item.cents = cents;
    item.note = cleanNote;
    item.category = finalCat;
    item.createdAt = QDateTime::currentMSecsSinceEpoch();

    QVector<Expense> next = m_expenses;
    next.append(item);
    pushMutation(tr("Add %1").arg(cleanNote), std::move(next));
    setStatus(tr("Added %1 · %2").arg(formatAmount(cents), cleanNote), false);
    return true;
}

bool Backend::updateExpense(const QString &id, qint64 cents, const QString &note,
                            const QString &category, const QString &dateIso) {
    if (cents <= 0) {
        setStatus(tr("Amount must be greater than zero"), true);
        return false;
    }

    QVector<Expense> next = m_expenses;
    bool found = false;
    QString finalNote;
    for (auto &e : next) {
        if (e.id == id) {
            const QDate date = dateIso.isEmpty() ? e.date : QDate::fromString(dateIso, Qt::ISODate);
            if (!date.isValid()) {
                setStatus(tr("Invalid date"), true);
                return false;
            }
            const QString finalCat = category.trimmed().isEmpty() ? QString() : resolveTag(category);
            e.cents = cents;
            e.category = finalCat;
            e.note = note.trimmed().isEmpty()
                         ? (finalCat.isEmpty() ? tr("Expense") : categoryLabel(finalCat))
                         : note.trimmed();
            e.date = date;
            finalNote = e.note;
            found = true;
            break;
        }
    }
    if (!found)
        return false;

    pushMutation(tr("Edit %1").arg(finalNote), std::move(next));
    setStatus(tr("Updated %1").arg(finalNote), false);
    return true;
}

bool Backend::parseAndUpdateExpense(const QString &id, const QString &amountExpr, const QString &note,
                                    const QString &category, const QString &dateIso) {
    qint64 cents = 0;
    if (!evaluateAmountExpression(amountExpr, &cents)) {
        setStatus(tr("Enter a valid positive amount"), true);
        return false;
    }
    return updateExpense(id, cents, note, category, dateIso);
}

bool Backend::deleteExpense(const QString &id) {
    QVector<Expense> next;
    next.reserve(m_expenses.size());
    QString removedNote;
    qint64 removedCents = 0;
    bool found = false;
    for (const auto &e : m_expenses) {
        if (e.id == id) {
            found = true;
            removedNote = e.note;
            removedCents = e.cents;
        } else {
            next.append(e);
        }
    }
    if (!found)
        return false;

    pushMutation(tr("Delete %1").arg(removedNote), std::move(next));
    setStatus(tr("Deleted %1 (%2) — Ctrl+Z to undo").arg(removedNote, formatAmount(removedCents)), false);
    return true;
}

bool Backend::addTag(const QString &name, const QString &colorKey) {
    const QString cleanName = name.trimmed().left(28);
    if (cleanName.isEmpty()) {
        setStatus(tr("Tag name cannot be empty"), true);
        return false;
    }
    for (const auto &t : m_tags) {
        if (tagDisplayName(t).compare(cleanName, Qt::CaseInsensitive) == 0 ||
            t.name.compare(cleanName, Qt::CaseInsensitive) == 0) {
            setStatus(tr("Tag \"%1\" already exists").arg(cleanName), true);
            return false;
        }
    }

    QString baseId = cleanName.toLower().replace(QRegularExpression(R"re([^a-z0-9]+)re"), "-");
    baseId.remove(QRegularExpression(R"re(^-+|-+$)re"));
    if (baseId.isEmpty())
        baseId = "tag";

    QString uniqueId = baseId;
    int suffix = 2;
    auto idExists = [&](const QString &cand) {
        for (const auto &t : m_tags)
            if (t.id == cand)
                return true;
        return false;
    };
    while (idExists(uniqueId))
        uniqueId = QString("%1-%2").arg(baseId).arg(suffix++);

    const QString safeColor = tagColors().contains(colorKey) ? colorKey : QString("accent");
    m_tags.append(TagDef{uniqueId, cleanName, safeColor, true});
    m_tagsCustomized = true;

    QString err;
    if (!saveToDisk(&err))
        setStatus(err, true);
    else
        setStatus(tr("Added tag %1").arg(cleanName), false);
    rebuildDerived();
    emit stateChanged();
    return true;
}

bool Backend::updateTag(const QString &id, const QString &name, const QString &colorKey) {
    const QString cleanName = name.trimmed().left(28);
    if (cleanName.isEmpty()) {
        setStatus(tr("Tag name cannot be empty"), true);
        return false;
    }

    int targetIdx = -1;
    for (int i = 0; i < m_tags.size(); ++i) {
        if (m_tags.at(i).id == id) {
            targetIdx = i;
        } else if (tagDisplayName(m_tags.at(i)).compare(cleanName, Qt::CaseInsensitive) == 0 ||
                   m_tags.at(i).name.compare(cleanName, Qt::CaseInsensitive) == 0) {
            setStatus(tr("Tag \"%1\" already exists").arg(cleanName), true);
            return false;
        }
    }
    if (targetIdx < 0)
        return false;

    TagDef &tag = m_tags[targetIdx];
    const QString currentShown = tagDisplayName(tag);
    if (cleanName != currentShown) {
        tag.name = cleanName;
        tag.customName = true;
    }
    if (tagColors().contains(colorKey))
        tag.colorKey = colorKey;
    m_tagsCustomized = true;

    QString err;
    if (!saveToDisk(&err))
        setStatus(err, true);
    else
        setStatus(tr("Updated tag %1").arg(cleanName), false);
    rebuildDerived();
    emit stateChanged();
    return true;
}

bool Backend::deleteTag(const QString &id) {
    int idx = -1;
    QString removedName;
    for (int i = 0; i < m_tags.size(); ++i) {
        if (m_tags.at(i).id == id) {
            idx = i;
            removedName = tagDisplayName(m_tags.at(i));
            break;
        }
    }
    if (idx < 0)
        return false;

    m_tags.removeAt(idx);
    m_tagsCustomized = true;
    for (auto &e : m_expenses) {
        if (e.category == id)
            e.category.clear();
    }

    QString err;
    if (!saveToDisk(&err))
        setStatus(err, true);
    else
        setStatus(tr("Removed tag %1").arg(removedName), false);
    rebuildDerived();
    emit stateChanged();
    return true;
}

void Backend::selectDate(const QString &dateIso) {
    const QDate date = QDate::fromString(dateIso, Qt::ISODate);
    if (!date.isValid() || date == m_selectedDate)
        return;
    m_selectedDate = date;
    rebuildDerived();
    emit stateChanged();
}

void Backend::selectToday() {
    const QDate today = QDate::currentDate();
    if (m_selectedDate == today)
        return;
    m_selectedDate = today;
    rebuildDerived();
    emit stateChanged();
}

void Backend::stepDay(int delta) {
    m_selectedDate = m_selectedDate.addDays(delta);
    rebuildDerived();
    emit stateChanged();
}

void Backend::stepWeek(int delta) {
    m_selectedDate = m_selectedDate.addDays(delta * 7);
    rebuildDerived();
    emit stateChanged();
}

void Backend::stepMonth(int delta) {
    m_selectedDate = m_selectedDate.addMonths(delta);
    rebuildDerived();
    emit stateChanged();
}

void Backend::syncInitialLanguage(const QString &language) {
    if (!m_appLanguage.isEmpty())
        return;
    m_appLanguage = (language == "de") ? QString("de") : QString("en");
}

void Backend::updateSettings(const QString &currencySymbol, int currencyDecimals,
                             const QString &budgetExpr, bool weekStartsSunday,
                             const QString &language) {
    const QString sym = currencySymbol.trimmed().isEmpty() ? QString("$") : currencySymbol.trimmed().left(6);
    const int decimals = qBound(0, currencyDecimals, 2);

    qint64 budget = 0;
    const QString cleanBudget = budgetExpr.trimmed();
    if (!cleanBudget.isEmpty() && cleanBudget != "0") {
        if (!evaluateAmountExpression(cleanBudget, &budget)) {
            setStatus(tr("Budget must be empty, 0, or a valid amount"), true);
            return;
        }
    }

    bool langChanged = false;
    if (!language.trimmed().isEmpty()) {
        const QString normalizedLang = (language.trimmed() == "de") ? QString("de") : QString("en");
        if (normalizedLang != m_appLanguage) {
            m_appLanguage = normalizedLang;
            langChanged = true;
        }
    }

    m_currencySymbol = sym;
    m_currencyDecimals = decimals;
    m_monthlyBudgetCents = budget;
    m_weekStartsSunday = weekStartsSunday;

    QString err;
    const bool saved = saveToDisk(&err);
    if (langChanged)
        emit languageChanged(m_appLanguage);
    if (!saved)
        setStatus(err, true);
    else
        setStatus(tr("Saved settings"), false);
    rebuildDerived();
    emit stateChanged();
}

void Backend::undo() {
    if (!canUndo())
        return;
    const HistoryEntry &entry = m_history.at(m_undoIndex - 1);
    m_expenses = entry.before;
    --m_undoIndex;
    saveToDisk();
    rebuildDerived();
    setStatus(tr("Undid: %1").arg(entry.label), false);
    emit stateChanged();
}

void Backend::redo() {
    if (!canRedo())
        return;
    const HistoryEntry &entry = m_history.at(m_undoIndex);
    m_expenses = entry.after;
    ++m_undoIndex;
    saveToDisk();
    rebuildDerived();
    setStatus(tr("Redid: %1").arg(entry.label), false);
    emit stateChanged();
}

QString Backend::undoLabel() const {
    return canUndo() ? m_history.at(m_undoIndex - 1).label : QString();
}

QString Backend::redoLabel() const {
    return canRedo() ? m_history.at(m_undoIndex).label : QString();
}

void Backend::exportCsvViaPortal() {
    if (!m_filePicker) {
        setStatus(tr("File picker unavailable"), true);
        return;
    }
    const QString suggested = QString("tallybook-%1.csv").arg(m_selectedDate.toString("yyyy-MM"));
    m_filePicker->saveFile(tr("Export Expenses (CSV)"), suggested, {"*.csv"}, [this](const QString &path) {
        if (path.isEmpty())
            return;
        QString err;
        if (exportCsvToFile(path, m_scope, &err))
            setStatus(tr("Exported %1").arg(QFileInfo(path).fileName()), false);
        else
            setStatus(err, true);
    });
}

void Backend::importViaPortal() {
    if (!m_filePicker) {
        setStatus(tr("File picker unavailable"), true);
        return;
    }
    m_filePicker->openFile(tr("Import Expenses (CSV, Markdown, or JSON)"), {"*.csv", "*.md", "*.json"}, [this](const QString &path) {
        if (path.isEmpty())
            return;
        QString err;
        const int count = importFromFile(path, &err);
        if (count >= 0)
            setStatus(tr("Imported %n expenses", "", count), false);
        else
            setStatus(err, true);
    });
}

void Backend::openReadableFolder() const {
    QDir().mkpath(m_readableDir);
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_readableDir));
}

void Backend::clearStatus() {
    if (m_statusMessage.isEmpty())
        return;
    m_statusMessage.clear();
    m_statusIsError = false;
    emit statusChanged();
}

void Backend::refreshLocale() {
    rebuildDerived();
    emit stateChanged();
}

QVector<Expense> Backend::expensesForScope(const QString &scope, const QDate &anchorDate) const {
    const QDate anchor = anchorDate.isValid() ? anchorDate : QDate::currentDate();
    const QDate wStart = weekStartFor(anchor);
    const QDate wEnd = wStart.addDays(6);
    const QDate mStart(anchor.year(), anchor.month(), 1);
    const QDate mEnd(anchor.year(), anchor.month(), anchor.daysInMonth());

    QVector<Expense> items;
    for (const auto &e : m_expenses) {
        if (scope == "day" && e.date != anchor)
            continue;
        if (scope == "week" && (e.date < wStart || e.date > wEnd))
            continue;
        if (scope == "month" && (e.date < mStart || e.date > mEnd))
            continue;
        items.append(e);
    }

    std::sort(items.begin(), items.end(), [](const Expense &a, const Expense &b) {
        if (a.date != b.date)
            return a.date > b.date;
        return a.createdAt > b.createdAt;
    });
    return items;
}

QString Backend::exportCsvString(const QString &scope) const {
    const QVector<Expense> items = expensesForScope(scope, m_selectedDate);

    QString csv = "date,category,amount,currency,note\n";
    for (const auto &e : items) {
        const QString amountStr = QString::number(static_cast<double>(e.cents) / 100.0, 'f', m_currencyDecimals);
        csv += QString("%1,%2,%3,%4,%5\n")
                   .arg(e.date.toString(Qt::ISODate), csvEscape(e.category), amountStr,
                        csvEscape(m_currencySymbol), csvEscape(e.note));
    }
    return csv;
}

bool Backend::exportCsvToFile(const QString &filePath, const QString &scope, QString *errorOut) const {
    return writeTextAtomically(filePath, exportCsvString(scope).toUtf8(), errorOut);
}

QString Backend::exportMarkdownString(const QString &scope) const {
    const QVector<Expense> items = expensesForScope(scope, m_selectedDate);

    qint64 grandTotalCents = 0;
    QMap<QString, QPair<int, qint64>> monthTotals;
    QMap<QDate, QPair<int, qint64>> weekTotals;
    QHash<QString, QPair<int, qint64>> categoryTotals;
    QHash<QDate, QPair<int, qint64>> dayTotals;
    for (const auto &e : items) {
        grandTotalCents += e.cents;
        auto &mEntry = monthTotals[e.date.toString("yyyy-MM")];
        mEntry.first += 1;
        mEntry.second += e.cents;

        auto &wEntry = weekTotals[weekStartFor(e.date)];
        wEntry.first += 1;
        wEntry.second += e.cents;

        auto &cEntry = categoryTotals[e.category];
        cEntry.first += 1;
        cEntry.second += e.cents;

        auto &dEntry = dayTotals[e.date];
        dEntry.first += 1;
        dEntry.second += e.cents;
    }

    QString md;
    md += "# " + tr("TallyBook Expenses") + "\n\n";
    QString meta = QString("> %1 · %2: %3 · %4: %5 · %6: %7")
                       .arg(tr("Updated: %1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm")),
                            tr("Currency"), markdownCellEscape(m_currencySymbol),
                            tr("Entries"), QString::number(items.size()),
                            tr("Total"), markdownCellEscape(formatAmount(grandTotalCents)));
    if (m_monthlyBudgetCents > 0) {
        meta += QString(" · %1: %2").arg(tr("Budget"), markdownCellEscape(formatAmount(m_monthlyBudgetCents)));
    }
    md += meta + "\n\n";

    if (items.isEmpty()) {
        md += "_" + tr("No expenses recorded yet.") + "_\n";
        return md;
    }

    // Monthly totals + graph
    qint64 maxMonthCents = 0;
    for (auto it = monthTotals.constBegin(); it != monthTotals.constEnd(); ++it)
        maxMonthCents = qMax(maxMonthCents, it.value().second);

    md += "## " + tr("Monthly Summary") + "\n\n";
    md += QString("| %1 | %2 | %3 | %4 |\n| --- | ---: | ---: | --- |\n")
              .arg(tr("Month"), tr("Entries"), tr("Total"), tr("Graph"));
    const QStringList monthKeys = monthTotals.keys();
    for (int i = monthKeys.size() - 1; i >= 0; --i) {
        const QString &month = monthKeys.at(i);
        const auto &stat = monthTotals.value(month);
        md += QString("| %1 | %2 | %3 | `%4` |\n")
                  .arg(month, QString::number(stat.first), markdownCellEscape(formatAmount(stat.second)),
                       makeAsciiBar(stat.second, maxMonthCents));
    }

    // Weekly totals + graph
    qint64 maxWeekCents = 0;
    for (auto it = weekTotals.constBegin(); it != weekTotals.constEnd(); ++it)
        maxWeekCents = qMax(maxWeekCents, it.value().second);

    md += "\n## " + tr("Weekly Summary") + "\n\n";
    md += QString("| %1 | %2 | %3 | %4 |\n| --- | ---: | ---: | --- |\n")
              .arg(tr("Week"), tr("Entries"), tr("Total"), tr("Graph"));
    const QList<QDate> weekKeys = weekTotals.keys();
    for (int i = weekKeys.size() - 1; i >= 0; --i) {
        const QDate wStart = weekKeys.at(i);
        const QDate wEnd = wStart.addDays(6);
        const auto &stat = weekTotals.value(wStart);
        md += QString("| %1 .. %2 | %3 | %4 | `%5` |\n")
                  .arg(wStart.toString(Qt::ISODate), wEnd.toString(Qt::ISODate),
                       QString::number(stat.first), markdownCellEscape(formatAmount(stat.second)),
                       makeAsciiBar(stat.second, maxWeekCents));
    }

    // Category breakdown + graph
    struct CatRow {
        QString id;
        int count;
        qint64 cents;
    };
    QVector<CatRow> catRows;
    for (auto it = categoryTotals.constBegin(); it != categoryTotals.constEnd(); ++it)
        catRows.append(CatRow{it.key(), it.value().first, it.value().second});
    std::sort(catRows.begin(), catRows.end(), [](const CatRow &a, const CatRow &b) {
        return a.cents > b.cents;
    });

    md += "\n## " + tr("Category Breakdown") + "\n\n";
    md += QString("| %1 | %2 | %3 | %4 | %5 |\n| --- | ---: | ---: | ---: | --- |\n")
              .arg(tr("Category"), tr("Entries"), tr("Total"), tr("Share"), tr("Graph"));
    for (const auto &row : catRows) {
        const double pct = grandTotalCents > 0 ? (static_cast<double>(row.cents) * 100.0 / grandTotalCents) : 0.0;
        const QString pctText = QLocale().toString(pct, 'f', 1) + "%";
        const QString label = markdownCellEscape(row.id.isEmpty() ? tr("Untagged") : categoryLabel(row.id));
        md += QString("| %1 | %2 | %3 | %4 | `%5` |\n")
                  .arg(label, QString::number(row.count), markdownCellEscape(formatAmount(row.cents)),
                       pctText, makeAsciiBar(row.cents, grandTotalCents));
    }

    // Daily expenses grouped by date with daily graph bar
    qint64 maxDayCents = 0;
    for (auto it = dayTotals.constBegin(); it != dayTotals.constEnd(); ++it)
        maxDayCents = qMax(maxDayCents, it.value().second);

    md += "\n## " + tr("Daily Expenses") + "\n";
    QDate currentDay;
    for (const auto &e : items) {
        if (e.date != currentDay) {
            currentDay = e.date;
            const auto &dStat = dayTotals.value(currentDay);
            md += QString("\n### %1 · %2 (%3) `%4`\n\n")
                      .arg(currentDay.toString(Qt::ISODate),
                           markdownCellEscape(formatAmount(dStat.second)),
                           QString::number(dStat.first),
                           makeAsciiBar(dStat.second, maxDayCents));
            md += QString("| %1 | %2 | %3 |\n| ---: | --- | --- |\n")
                      .arg(tr("Amount"), tr("Category"), tr("Note"));
        }
        const QString catText = markdownCellEscape(e.category.isEmpty() ? tr("Untagged") : categoryLabel(e.category));
        md += QString("| %1 | %2 | %3 |\n")
                  .arg(markdownCellEscape(formatAmount(e.cents)), catText, markdownCellEscape(e.note));
    }

    return md;
}

bool Backend::exportMarkdownToFile(const QString &filePath, const QString &scope, QString *errorOut) const {
    return writeTextAtomically(filePath, exportMarkdownString(scope).toUtf8(), errorOut);
}

bool Backend::parseCsvBytes(const QByteArray &raw, QVector<Expense> *out) const {
    const QString text = QString::fromUtf8(raw);
    const QStringList lines = text.split(QRegularExpression(R"re(\r?\n)re"), Qt::SkipEmptyParts);
    const qint64 baseTs = QDateTime::currentMSecsSinceEpoch();
    for (int i = 0; i < lines.size(); ++i) {
        const QStringList cols = parseCsvLine(lines.at(i));
        if (cols.size() < 3)
            continue;
        if (i == 0 && cols.at(0).trimmed().compare("date", Qt::CaseInsensitive) == 0)
            continue;
        const QDate date = QDate::fromString(cols.at(0).trimmed(), Qt::ISODate);
        qint64 cents = 0;
        const bool hasCat = cols.size() >= 5;
        const QString amountText = hasCat ? cols.at(2) : cols.at(1);
        if (!date.isValid() || !evaluateAmountExpression(amountText, &cents))
            continue;

        Expense e;
        e.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        e.date = date;
        e.cents = cents;
        const QString rawCat = hasCat ? cols.at(1).trimmed() : QString();
        e.category = resolveTag(rawCat);
        e.note = (hasCat ? cols.at(4) : cols.at(2)).trimmed();
        if (e.note.isEmpty())
            e.note = e.category.isEmpty() ? tr("Expense") : categoryLabel(e.category);
        e.createdAt = baseTs - i;
        out->append(e);
    }
    return !out->isEmpty();
}

bool Backend::parseMarkdownBytes(const QByteArray &raw, QVector<Expense> *out, QString *currencyOut) const {
    const QString text = QString::fromUtf8(raw);
    const QStringList lines = text.split(QRegularExpression(R"re(\r?\n)re"), Qt::SkipEmptyParts);
    const qint64 baseTs = QDateTime::currentMSecsSinceEpoch();
    static const QRegularExpression currencyRe(R"re((?:Currency|Währung):\s*([^·\n]+))re");

    QString detectedCurrency;
    QDate currentDate;
    int rowIdx = 0;

    for (const QString &rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.startsWith('>') && detectedCurrency.isEmpty()) {
            const auto match = currencyRe.match(line);
            if (match.hasMatch()) {
                detectedCurrency = match.captured(1).trimmed();
                if (currencyOut && currencyOut->isEmpty())
                    *currencyOut = detectedCurrency;
            }
            continue;
        }
        if (line.startsWith("### ")) {
            const QDate d = QDate::fromString(line.mid(4, 10).trimmed(), Qt::ISODate);
            currentDate = d;
            continue;
        }
        if (line.startsWith("## ") || line.startsWith("# ")) {
            currentDate = QDate();
            continue;
        }
        if (!currentDate.isValid() || !line.startsWith('|'))
            continue;

        const QStringList cols = splitMarkdownRow(line);
        if (cols.size() < 3 || isMarkdownSeparatorRow(cols))
            continue;
        if (cols.at(0).compare("Amount", Qt::CaseInsensitive) == 0 ||
            cols.at(0).compare("Betrag", Qt::CaseInsensitive) == 0)
            continue;

        QString amountText = cols.at(0);
        if (!detectedCurrency.isEmpty())
            amountText.remove(detectedCurrency);
        if (!m_currencySymbol.isEmpty())
            amountText.remove(m_currencySymbol);

        qint64 cents = 0;
        if (!evaluateAmountExpression(amountText, &cents))
            continue;

        Expense e;
        e.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        e.date = currentDate;
        e.cents = cents;

        const QString rawCat = cols.at(1).trimmed();
        if (rawCat.compare("Untagged", Qt::CaseInsensitive) != 0 &&
            rawCat.compare("Ohne Tag", Qt::CaseInsensitive) != 0 &&
            !rawCat.isEmpty()) {
            const QString resolved = resolveTag(rawCat);
            e.category = (resolved.isEmpty() && currencyOut) ? rawCat : resolved;
        }

        e.note = cols.at(2).trimmed();
        if (e.note.isEmpty())
            e.note = e.category.isEmpty() ? tr("Expense") : categoryLabel(e.category);
        e.createdAt = baseTs - (rowIdx++);
        out->append(e);
    }
    return !out->isEmpty();
}

int Backend::importFromFile(const QString &filePath, QString *errorOut) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorOut)
            *errorOut = tr("Cannot open %1").arg(filePath);
        return -1;
    }

    const QByteArray raw = file.readAll();
    QVector<Expense> imported;
    if (filePath.endsWith(".json", Qt::CaseInsensitive)) {
        const QJsonDocument doc = QJsonDocument::fromJson(raw);
        const QJsonArray arr = doc.isObject() ? doc.object().value("expenses").toArray() : doc.array();
        for (const auto &v : arr) {
            const QJsonObject o = v.toObject();
            const QDate date = QDate::fromString(o.value("date").toString(), Qt::ISODate);
            const qint64 cents = o.value("cents").toInteger(0);
            if (!date.isValid() || cents <= 0)
                continue;
            Expense e;
            e.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
            e.date = date;
            e.cents = cents;
            e.category = resolveTag(o.value("category").toString());
            e.note = o.value("note").toString().trimmed();
            if (e.note.isEmpty())
                e.note = e.category.isEmpty() ? tr("Expense") : categoryLabel(e.category);
            e.createdAt = o.value("createdAt").toInteger(QDateTime::currentMSecsSinceEpoch());
            imported.append(e);
        }
    } else if (filePath.endsWith(".md", Qt::CaseInsensitive) ||
               filePath.endsWith(".markdown", Qt::CaseInsensitive)) {
        parseMarkdownBytes(raw, &imported);
    } else {
        parseCsvBytes(raw, &imported);
    }

    if (imported.isEmpty()) {
        if (errorOut)
            *errorOut = tr("No valid expenses found in file");
        return -1;
    }

    QVector<Expense> next = m_expenses;
    next.append(imported);
    pushMutation(tr("Import %n expenses", "", imported.size()), std::move(next));
    return imported.size();
}

QVariantMap Backend::summaryForDate(const QDate &date) const {
    const QDate anchor = date.isValid() ? date : QDate::currentDate();
    const QDate wStart = weekStartFor(anchor);
    const QDate wEnd = wStart.addDays(6);
    const QDate mStart(anchor.year(), anchor.month(), 1);
    const QDate mEnd(anchor.year(), anchor.month(), anchor.daysInMonth());

    int dCount = 0, wCount = 0, mCount = 0;
    const qint64 dSum = sumRange(anchor, anchor, &dCount);
    const qint64 wSum = sumRange(wStart, wEnd, &wCount);
    const qint64 mSum = sumRange(mStart, mEnd, &mCount);

    QVariantMap map;
    map["date"] = anchor.toString(Qt::ISODate);
    map["currencySymbol"] = m_currencySymbol;
    map["currencyDecimals"] = m_currencyDecimals;
    map["daySumCents"] = dSum;
    map["daySumFormatted"] = formatAmount(dSum);
    map["dayCount"] = dCount;
    map["weekStart"] = wStart.toString(Qt::ISODate);
    map["weekEnd"] = wEnd.toString(Qt::ISODate);
    map["weekSumCents"] = wSum;
    map["weekSumFormatted"] = formatAmount(wSum);
    map["weekCount"] = wCount;
    map["month"] = anchor.toString("yyyy-MM");
    map["monthSumCents"] = mSum;
    map["monthSumFormatted"] = formatAmount(mSum);
    map["monthCount"] = mCount;
    map["monthlyBudgetCents"] = m_monthlyBudgetCents;
    return map;
}

QVariantList Backend::listForScope(const QString &scope, const QDate &anchorDate) const {
    const QVector<Expense> items = expensesForScope(scope, anchorDate);

    QVariantList out;
    for (const auto &e : items) {
        QVariantMap m;
        m["id"] = e.id;
        m["date"] = e.date.toString(Qt::ISODate);
        m["cents"] = e.cents;
        m["formattedAmount"] = formatAmount(e.cents);
        m["category"] = e.category;
        m["note"] = e.note;
        out.append(m);
    }
    return out;
}

bool Backend::syncReadableFile(QString *errorOut) const {
    return exportMarkdownToFile(markdownBackupPath(), "all", errorOut);
}

bool Backend::loadFromDisk() {
    auto tryRecoverFromMarkdown = [this]() -> bool {
        QFile mdFile(markdownBackupPath());
        if (!mdFile.exists() && m_dataFilePath == defaultDataFilePath()) {
            QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
            if (docs.isEmpty())
                docs = QDir::homePath() + "/Documents";
            const QString legacyMd = docs + "/Tally/expenses.md";
            if (QFile::exists(legacyMd))
                mdFile.setFileName(legacyMd);
        }
        if (!mdFile.exists() || !mdFile.open(QIODevice::ReadOnly))
            return false;
        QVector<Expense> recovered;
        QString recoveredCurrency;
        if (!parseMarkdownBytes(mdFile.readAll(), &recovered, &recoveredCurrency))
            return false;

        for (auto &e : recovered) {
            if (!e.category.isEmpty() && resolveTag(e.category).isEmpty()) {
                const QString id = normalizeAliasSlug(e.category);
                if (resolveTag(id).isEmpty()) {
                    m_tags.append(TagDef{id, e.category, "accent", true});
                    m_tagsCustomized = true;
                }
                e.category = id;
            }
        }
        m_expenses = std::move(recovered);
        if (!recoveredCurrency.isEmpty())
            m_currencySymbol = recoveredCurrency;
        return true;
    };

    QFile file(m_dataFilePath);
    if (!file.exists()) {
        if (tryRecoverFromMarkdown()) {
            saveToDisk();
            setStatus(tr("Recovered %n expenses from Markdown backup", "", m_expenses.size()), false);
        }
        return true;
    }
    if (!file.open(QIODevice::ReadOnly))
        return tryRecoverFromMarkdown();

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (!doc.isObject()) {
        if (tryRecoverFromMarkdown()) {
            const QString backup = m_dataFilePath + ".corrupt." +
                                   QString::number(QDateTime::currentSecsSinceEpoch());
            QFile::rename(m_dataFilePath, backup);
            saveToDisk();
            setStatus(tr("Recovered %n expenses from Markdown backup", "", m_expenses.size()), false);
            return true;
        }
        return false;
    }

    const QJsonObject root = doc.object();
    const QJsonObject settings = root.value("settings").toObject();
    if (!settings.isEmpty()) {
        const QString sym = settings.value("currencySymbol").toString();
        if (!sym.isEmpty())
            m_currencySymbol = sym;
        m_currencyDecimals = qBound(0, settings.value("currencyDecimals").toInt(2), 2);
        m_monthlyBudgetCents = qMax<qint64>(0, settings.value("monthlyBudgetCents").toInteger(0));
        m_weekStartsSunday = settings.value("weekStartsSunday").toBool(false);
        const QString lang = settings.value("language").toString();
        if (lang == "en" || lang == "de")
            m_appLanguage = lang;

        if (settings.contains("tags") && settings.value("tags").isArray()) {
            m_tagsCustomized = true;
            m_tags.clear();
            const QJsonArray tagArr = settings.value("tags").toArray();
            for (const auto &tv : tagArr) {
                const QJsonObject to = tv.toObject();
                const QString id = to.value("id").toString().trimmed();
                const QString name = to.value("name").toString().trimmed();
                if (id.isEmpty() || name.isEmpty())
                    continue;
                const QString ck = to.value("colorKey").toString("accent");
                const bool custom = to.value("customName").toBool(true);
                m_tags.append(TagDef{id, name, tagColors().contains(ck) ? ck : QString("accent"), custom});
            }
        }
    }

    m_expenses.clear();
    const QJsonArray arr = root.value("expenses").toArray();
    for (const auto &v : arr) {
        const QJsonObject o = v.toObject();
        const QDate date = QDate::fromString(o.value("date").toString(), Qt::ISODate);
        const qint64 cents = o.value("cents").toInteger(0);
        if (!date.isValid() || cents <= 0)
            continue;
        Expense e;
        e.id = o.value("id").toString();
        if (e.id.isEmpty())
            e.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        e.date = date;
        e.cents = cents;
        e.note = o.value("note").toString();
        e.category = resolveTag(o.value("category").toString());
        e.createdAt = o.value("createdAt").toInteger(0);
        m_expenses.append(e);
    }

    if (!QFile::exists(markdownBackupPath()))
        syncReadableFile();
    return true;
}

bool Backend::saveToDisk(QString *errorOut) {
    QJsonObject settings;
    settings["currencySymbol"] = m_currencySymbol;
    settings["currencyDecimals"] = m_currencyDecimals;
    settings["monthlyBudgetCents"] = m_monthlyBudgetCents;
    settings["weekStartsSunday"] = m_weekStartsSunday;
    if (!m_appLanguage.isEmpty())
        settings["language"] = m_appLanguage;

    if (m_tagsCustomized) {
        QJsonArray tagArr;
        for (const auto &t : m_tags) {
            QJsonObject to;
            to["id"] = t.id;
            to["name"] = t.name;
            to["colorKey"] = t.colorKey;
            to["customName"] = t.customName;
            tagArr.append(to);
        }
        settings["tags"] = tagArr;
    }

    QJsonArray arr;
    for (const auto &e : m_expenses) {
        QJsonObject o;
        o["id"] = e.id;
        o["date"] = e.date.toString(Qt::ISODate);
        o["cents"] = e.cents;
        o["note"] = e.note;
        o["category"] = e.category;
        o["createdAt"] = e.createdAt;
        arr.append(o);
    }

    QJsonObject root;
    root["version"] = 1;
    root["settings"] = settings;
    root["expenses"] = arr;

    // Atomic save: writes beside target then renames, preserving existing data on failure.
    if (!writeTextAtomically(m_dataFilePath, QJsonDocument(root).toJson(QJsonDocument::Indented), errorOut))
        return false;
    return syncReadableFile(errorOut);
}

void Backend::pushMutation(const QString &label, QVector<Expense> nextExpenses) {
    if (m_undoIndex < m_history.size())
        m_history.resize(m_undoIndex);
    HistoryEntry entry{label, m_expenses, std::move(nextExpenses)};
    m_expenses = entry.after;
    m_history.append(std::move(entry));
    if (m_history.size() > 100)
        m_history.removeFirst();
    m_undoIndex = m_history.size();

    QString err;
    if (!saveToDisk(&err))
        setStatus(err, true);
    rebuildDerived();
    emit stateChanged();
}

QString Backend::formatDayGroupHeader(const QDate &date) const {
    const QDate today = QDate::currentDate();
    const QLocale loc;
    const QString shortPattern = tr("ddd, MMM d");
    if (date == today)
        return tr("Today — %1").arg(loc.toString(date, shortPattern));
    if (date == today.addDays(-1))
        return tr("Yesterday — %1").arg(loc.toString(date, shortPattern));
    if (date.year() == today.year())
        return loc.toString(date, tr("dddd — MMM d"));
    return loc.toString(date, tr("dddd — MMM d, yyyy"));
}

void Backend::rebuildDerived() {
    const QDate today = QDate::currentDate();
    const QDate wStart = weekStartFor(m_selectedDate);
    const QDate wEnd = wStart.addDays(6);
    const QDate mStart(m_selectedDate.year(), m_selectedDate.month(), 1);
    const QDate mEnd(m_selectedDate.year(), m_selectedDate.month(), m_selectedDate.daysInMonth());

    QHash<QDate, qint64> daySums;
    QHash<QDate, int> dayCounts;
    for (const auto &e : m_expenses) {
        daySums[e.date] += e.cents;
        dayCounts[e.date] += 1;
    }

    // 1. Filtered & day-grouped expense stream.
    QVector<Expense> filtered;
    const QString query = m_searchQuery.trimmed().toLower();
    m_filteredSumCents = 0;
    for (const auto &e : m_expenses) {
        if (m_scope == "day" && e.date != m_selectedDate)
            continue;
        if (m_scope == "week" && (e.date < wStart || e.date > wEnd))
            continue;
        if (m_scope == "month" && (e.date < mStart || e.date > mEnd))
            continue;

        if (!query.isEmpty()) {
            const QString catLabel = categoryLabel(e.category).toLower();
            const QString amt = formatAmount(e.cents).toLower();
            if (!e.note.toLower().contains(query) && !e.category.toLower().contains(query) &&
                !catLabel.contains(query) && !amt.contains(query))
                continue;
        }
        filtered.append(e);
        m_filteredSumCents += e.cents;
    }

    std::sort(filtered.begin(), filtered.end(), [](const Expense &a, const Expense &b) {
        if (a.date != b.date)
            return a.date > b.date;
        return a.createdAt > b.createdAt;
    });

    QHash<QDate, qint64> filteredDaySums;
    for (const auto &e : filtered)
        filteredDaySums[e.date] += e.cents;

    m_filteredExpenses.clear();
    QDate prevDate;
    for (const auto &e : filtered) {
        QVariantMap row;
        row["id"] = e.id;
        row["dateIso"] = e.date.toString(Qt::ISODate);
        row["dayHeader"] = formatDayGroupHeader(e.date);
        row["isNewDayGroup"] = (e.date != prevDate);
        row["daySubtotalCents"] = filteredDaySums.value(e.date);
        row["cents"] = e.cents;
        row["editNumber"] = formatEditableNumber(e.cents);
        row["note"] = e.note;
        row["category"] = e.category;
        row["categoryLabel"] = e.category.isEmpty() ? QString() : categoryLabel(e.category);
        row["colorKey"] = categoryColorKey(e.category);
        m_filteredExpenses.append(row);
        prevDate = e.date;
    }

    // 2. 7-Day weekly velocity bar series.
    qint64 maxWeekDay = 1;
    for (int i = 0; i < 7; ++i)
        maxWeekDay = qMax(maxWeekDay, daySums.value(wStart.addDays(i), 0));

    const QLocale loc;
    m_weekDailySeries.clear();
    for (int i = 0; i < 7; ++i) {
        const QDate d = wStart.addDays(i);
        const qint64 sum = daySums.value(d, 0);
        QVariantMap bar;
        bar["dateIso"] = d.toString(Qt::ISODate);
        bar["dayShort"] = loc.toString(d, "ddd");
        bar["dayNum"] = d.day();
        bar["cents"] = sum;
        bar["count"] = dayCounts.value(d, 0);
        bar["isToday"] = (d == today);
        bar["isSelected"] = (d == m_selectedDate);
        bar["ratio"] = (sum == 0) ? 0.0 : static_cast<double>(sum) / static_cast<double>(maxWeekDay);
        m_weekDailySeries.append(bar);
    }

    // 3. Monthly spending heatmap calendar (35 or 42 cells depending on weeks spanned).
    qint64 maxMonthDay = 1;
    for (int day = 1; day <= mEnd.day(); ++day)
        maxMonthDay = qMax(maxMonthDay, daySums.value(QDate(mStart.year(), mStart.month(), day), 0));

    const QDate gridStart = weekStartFor(mStart);
    const int leadingDays = gridStart.daysTo(mStart);
    const int cellCount = (leadingDays + mEnd.day() > 35) ? 42 : 35;
    m_monthCalendarCells.clear();
    for (int i = 0; i < cellCount; ++i) {
        const QDate d = gridStart.addDays(i);
        const bool inMonth = (d.month() == mStart.month() && d.year() == mStart.year());
        const qint64 sum = daySums.value(d, 0);
        QVariantMap cell;
        cell["day"] = d.day();
        cell["dateIso"] = d.toString(Qt::ISODate);
        cell["inMonth"] = inMonth;
        cell["cents"] = sum;
        cell["count"] = dayCounts.value(d, 0);
        cell["isToday"] = (d == today);
        cell["isSelected"] = (d == m_selectedDate);
        cell["intensity"] = (sum == 0) ? 0.0 : static_cast<double>(sum) / static_cast<double>(maxMonthDay);
        m_monthCalendarCells.append(cell);
    }

    // 4. Tag breakdown for m_breakdownScope.
    QDate bStart = mStart, bEnd = mEnd;
    if (m_breakdownScope == "day") {
        bStart = m_selectedDate;
        bEnd = m_selectedDate;
    } else if (m_breakdownScope == "week") {
        bStart = wStart;
        bEnd = wEnd;
    }

    QHash<QString, qint64> catSums;
    QHash<QString, int> catCounts;
    qint64 breakdownTotal = 0;
    for (const auto &e : m_expenses) {
        if (e.date >= bStart && e.date <= bEnd) {
            catSums[e.category] += e.cents;
            catCounts[e.category] += 1;
            breakdownTotal += e.cents;
        }
    }

    struct CatRow {
        QString id;
        qint64 cents;
        int count;
    };
    QVector<CatRow> catRows;
    for (auto it = catSums.begin(); it != catSums.end(); ++it)
        catRows.append({it.key(), it.value(), catCounts.value(it.key())});
    std::sort(catRows.begin(), catRows.end(), [](const CatRow &a, const CatRow &b) {
        if (a.id.isEmpty() != b.id.isEmpty())
            return !a.id.isEmpty(); // Show named tags before Untagged on ties
        return a.cents > b.cents;
    });

    m_categoryBreakdown.clear();
    for (const auto &r : catRows) {
        QVariantMap m;
        m["id"] = r.id;
        m["label"] = categoryLabel(r.id);
        m["colorKey"] = categoryColorKey(r.id);
        m["cents"] = r.cents;
        m["count"] = r.count;
        m["share"] = (breakdownTotal == 0) ? 0.0 : static_cast<double>(r.cents) / static_cast<double>(breakdownTotal);
        m_categoryBreakdown.append(m);
    }

    // 5. Frequent quick-repeat presets learned from history.
    struct FreqItem {
        QString note;
        QString category;
        qint64 cents = 0;
        int hits = 0;
        qint64 latest = 0;
    };
    QHash<QString, FreqItem> freqMap;
    for (const auto &e : m_expenses) {
        const QString key = e.note.toLower() + "|" + e.category + "|" + QString::number(e.cents);
        auto &entry = freqMap[key];
        entry.note = e.note;
        entry.category = e.category;
        entry.cents = e.cents;
        entry.hits += 1;
        entry.latest = qMax(entry.latest, e.createdAt);
    }
    QVector<FreqItem> freqList = freqMap.values().toVector();
    std::sort(freqList.begin(), freqList.end(), [](const FreqItem &a, const FreqItem &b) {
        if (a.hits != b.hits)
            return a.hits > b.hits;
        return a.latest > b.latest;
    });
    m_frequentExpenses.clear();
    for (int i = 0; i < qMin(3, freqList.size()); ++i) {
        const auto &f = freqList.at(i);
        QVariantMap m;
        m["note"] = f.note;
        m["category"] = f.category;
        m["colorKey"] = categoryColorKey(f.category);
        m["cents"] = f.cents;
        m["hits"] = f.hits;
        m_frequentExpenses.append(m);
    }
}

void Backend::setStatus(const QString &message, bool isError) {
    m_statusMessage = message;
    m_statusIsError = isError;
    emit statusChanged();
}
