#pragma once

#include "filepicker.h"

#include <QDate>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>
#include <memory>

struct Expense {
    QString id;
    QDate date;
    qint64 cents = 0;
    QString note;
    QString category; // Tag ID, or empty when untagged
    qint64 createdAt = 0;
};

struct TagDef {
    QString id;
    QString name;
    QString colorKey = "accent";
    bool customName = false;
};

struct ParsedExpenseInput {
    bool valid = false;
    qint64 cents = 0;
    QString note;
    QString category;
    bool categoryExplicit = false;
    QDate date;
    bool dateExplicit = false;
    QString error;
};

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString selectedDateIso READ selectedDateIso NOTIFY stateChanged)
    Q_PROPERTY(QString selectedDateLabel READ selectedDateLabel NOTIFY stateChanged)
    Q_PROPERTY(bool isSelectedToday READ isSelectedToday NOTIFY stateChanged)
    Q_PROPERTY(QString scope READ scope WRITE setScope NOTIFY stateChanged)
    Q_PROPERTY(QString breakdownScope READ breakdownScope WRITE setBreakdownScope NOTIFY stateChanged)
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY stateChanged)

    Q_PROPERTY(QString currencySymbol READ currencySymbol NOTIFY stateChanged)
    Q_PROPERTY(int currencyDecimals READ currencyDecimals NOTIFY stateChanged)
    Q_PROPERTY(qint64 monthlyBudgetCents READ monthlyBudgetCents NOTIFY stateChanged)
    Q_PROPERTY(bool weekStartsSunday READ weekStartsSunday NOTIFY stateChanged)
    Q_PROPERTY(QString appLanguage READ appLanguage NOTIFY stateChanged)

    Q_PROPERTY(qint64 todaySumCents READ todaySumCents NOTIFY stateChanged)
    Q_PROPERTY(qint64 daySumCents READ daySumCents NOTIFY stateChanged)
    Q_PROPERTY(int dayCount READ dayCount NOTIFY stateChanged)

    Q_PROPERTY(qint64 weekSumCents READ weekSumCents NOTIFY stateChanged)
    Q_PROPERTY(int weekCount READ weekCount NOTIFY stateChanged)
    Q_PROPERTY(qint64 prevWeekSumCents READ prevWeekSumCents NOTIFY stateChanged)
    Q_PROPERTY(QString weekRangeLabel READ weekRangeLabel NOTIFY stateChanged)

    Q_PROPERTY(qint64 monthSumCents READ monthSumCents NOTIFY stateChanged)
    Q_PROPERTY(int monthCount READ monthCount NOTIFY stateChanged)
    Q_PROPERTY(qint64 prevMonthSumCents READ prevMonthSumCents NOTIFY stateChanged)
    Q_PROPERTY(QString monthLabel READ monthLabel NOTIFY stateChanged)
    Q_PROPERTY(qint64 monthDailyAvgCents READ monthDailyAvgCents NOTIFY stateChanged)
    Q_PROPERTY(qint64 monthProjectedCents READ monthProjectedCents NOTIFY stateChanged)
    Q_PROPERTY(int remainingMonthDays READ remainingMonthDays NOTIFY stateChanged)

    Q_PROPERTY(int totalCount READ totalCount NOTIFY stateChanged)
    Q_PROPERTY(qint64 filteredSumCents READ filteredSumCents NOTIFY stateChanged)
    Q_PROPERTY(int filteredCount READ filteredCount NOTIFY stateChanged)

    Q_PROPERTY(QVariantList categories READ categories NOTIFY stateChanged)
    Q_PROPERTY(QStringList tagColors READ tagColors CONSTANT)
    Q_PROPERTY(QVariantList expenses READ expenses NOTIFY stateChanged)
    Q_PROPERTY(QVariantList weekDailySeries READ weekDailySeries NOTIFY stateChanged)
    Q_PROPERTY(QVariantList monthCalendarCells READ monthCalendarCells NOTIFY stateChanged)
    Q_PROPERTY(QVariantList categoryBreakdown READ categoryBreakdown NOTIFY stateChanged)
    Q_PROPERTY(QVariantList frequentExpenses READ frequentExpenses NOTIFY stateChanged)

    Q_PROPERTY(bool canUndo READ canUndo NOTIFY stateChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY stateChanged)
    QString undoLabel() const;
    Q_PROPERTY(QString undoLabel READ undoLabel NOTIFY stateChanged)
    Q_PROPERTY(QString redoLabel READ redoLabel NOTIFY stateChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusChanged)
    Q_PROPERTY(bool statusIsError READ statusIsError NOTIFY statusChanged)
    Q_PROPERTY(QString readableDirPath READ readableDirPath CONSTANT)
    Q_PROPERTY(QString markdownBackupPath READ markdownBackupPath CONSTANT)

public:
    explicit Backend(const QString &dataFilePath = {}, std::unique_ptr<FilePicker> filePicker = nullptr,
                     QObject *parent = nullptr);
    ~Backend() override;

    static QString defaultDataFilePath();
    static QString defaultReadableDir();
    static QVector<TagDef> defaultTags();

    QString selectedDateIso() const { return m_selectedDate.toString(Qt::ISODate); }
    QString selectedDateLabel() const;
    bool isSelectedToday() const { return m_selectedDate == QDate::currentDate(); }
    QString scope() const { return m_scope; }
    void setScope(const QString &scope);
    QString breakdownScope() const { return m_breakdownScope; }
    void setBreakdownScope(const QString &scope);
    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString &query);

    QString currencySymbol() const { return m_currencySymbol; }
    int currencyDecimals() const { return m_currencyDecimals; }
    qint64 monthlyBudgetCents() const { return m_monthlyBudgetCents; }
    bool weekStartsSunday() const { return m_weekStartsSunday; }
    QString appLanguage() const { return m_appLanguage; }
    void syncInitialLanguage(const QString &language);

    qint64 todaySumCents() const;
    qint64 daySumCents() const;
    int dayCount() const;

    qint64 weekSumCents() const;
    int weekCount() const;
    qint64 prevWeekSumCents() const;
    QString weekRangeLabel() const;

    qint64 monthSumCents() const;
    int monthCount() const;
    qint64 prevMonthSumCents() const;
    QString monthLabel() const;
    qint64 monthDailyAvgCents() const;
    qint64 monthProjectedCents() const;
    int remainingMonthDays() const;

    int totalCount() const { return m_expenses.size(); }
    qint64 filteredSumCents() const { return m_filteredSumCents; }
    int filteredCount() const { return m_filteredExpenses.size(); }

    QVariantList categories() const;
    QStringList tagColors() const;
    QVariantList expenses() const { return m_filteredExpenses; }
    QVariantList weekDailySeries() const { return m_weekDailySeries; }
    QVariantList monthCalendarCells() const { return m_monthCalendarCells; }
    QVariantList categoryBreakdown() const { return m_categoryBreakdown; }
    QVariantList frequentExpenses() const { return m_frequentExpenses; }

    bool canUndo() const { return m_undoIndex > 0; }
    bool canRedo() const { return m_undoIndex < m_history.size(); }
    QString redoLabel() const;
    QString statusMessage() const { return m_statusMessage; }
    bool statusIsError() const { return m_statusIsError; }

    Q_INVOKABLE QString formatAmount(qint64 cents) const;
    Q_INVOKABLE QString formatNumber(qint64 cents) const;
    Q_INVOKABLE QString formatEditableNumber(qint64 cents) const;
    Q_INVOKABLE QString categoryLabel(const QString &categoryId) const;
    Q_INVOKABLE QString categoryColorKey(const QString &categoryId) const;
    Q_INVOKABLE QVariantMap previewInput(const QString &text, const QString &forcedCategory = {}) const;
    Q_INVOKABLE bool addQuickExpense(const QString &text, const QString &forcedCategory = {});
    Q_INVOKABLE bool addExpense(qint64 cents, const QString &note, const QString &category = {},
                                const QString &dateIso = {});
    Q_INVOKABLE bool updateExpense(const QString &id, qint64 cents, const QString &note,
                                   const QString &category, const QString &dateIso = {});
    Q_INVOKABLE bool deleteExpense(const QString &id);
    Q_INVOKABLE bool parseAndUpdateExpense(const QString &id, const QString &amountExpr, const QString &note,
                                           const QString &category, const QString &dateIso);

    Q_INVOKABLE bool addTag(const QString &name, const QString &colorKey = "accent");
    Q_INVOKABLE bool updateTag(const QString &id, const QString &name, const QString &colorKey);
    Q_INVOKABLE bool deleteTag(const QString &id);

    Q_INVOKABLE void selectDate(const QString &dateIso);
    Q_INVOKABLE void selectToday();
    Q_INVOKABLE void stepDay(int delta);
    Q_INVOKABLE void stepWeek(int delta);
    Q_INVOKABLE void stepMonth(int delta);
    Q_INVOKABLE void updateSettings(const QString &currencySymbol, int currencyDecimals,
                                    const QString &budgetExpr, bool weekStartsSunday,
                                    const QString &language = {});

    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void exportCsvViaPortal();
    Q_INVOKABLE void importViaPortal();
    Q_INVOKABLE void openReadableFolder() const;
    Q_INVOKABLE void clearStatus();
    Q_INVOKABLE void refreshLocale();

    // Synchronous APIs used by CLI and unit tests.
    bool exportCsvToFile(const QString &filePath, const QString &scope = "all", QString *errorOut = nullptr) const;
    QString exportCsvString(const QString &scope = "all") const;
    bool exportMarkdownToFile(const QString &filePath, const QString &scope = "all", QString *errorOut = nullptr) const;
    QString exportMarkdownString(const QString &scope = "all") const;
    int importFromFile(const QString &filePath, QString *errorOut = nullptr);
    QVariantMap summaryForDate(const QDate &date) const;
    QVariantList listForScope(const QString &scope, const QDate &anchorDate) const;

    ParsedExpenseInput parseQuickInput(const QString &raw, const QDate &defaultDate,
                                       const QString &forcedCategory = {}) const;
    QString resolveTag(const QString &token) const;

    static ParsedExpenseInput parseInput(const QString &raw, const QDate &defaultDate,
                                         const QString &forcedCategory = {},
                                         const QVector<TagDef> &tags = defaultTags());
    static bool evaluateAmountExpression(const QString &expr, qint64 *centsOut);
    static QString resolveTagInList(const QString &token, const QVector<TagDef> &tags);

    QString dataFilePath() const { return m_dataFilePath; }
    QString readableDirPath() const { return m_readableDir; }
    QString markdownBackupPath() const;
    const QVector<Expense> &rawExpenses() const { return m_expenses; }
    const QVector<TagDef> &tags() const { return m_tags; }

signals:
    void stateChanged();
    void statusChanged();
    void languageChanged(const QString &language);

private:
    struct HistoryEntry {
        QString label;
        QVector<Expense> before;
        QVector<Expense> after;
    };

    QDate weekStartFor(const QDate &date) const;
    QDate weekEndFor(const QDate &date) const;
    QVector<Expense> expensesForScope(const QString &scope, const QDate &anchorDate) const;
    qint64 sumRange(const QDate &from, const QDate &to, int *countOut = nullptr) const;
    QString formatDayGroupHeader(const QDate &date) const;
    QString tagDisplayName(const TagDef &tag) const;

    bool parseCsvBytes(const QByteArray &raw, QVector<Expense> *out) const;
    bool parseMarkdownBytes(const QByteArray &raw, QVector<Expense> *out, QString *currencyOut = nullptr) const;
    bool syncReadableFile(QString *errorOut = nullptr) const;
    bool loadFromDisk();
    bool saveToDisk(QString *errorOut = nullptr);
    void pushMutation(const QString &label, QVector<Expense> nextExpenses);
    void rebuildDerived();
    void setStatus(const QString &message, bool isError = false);

    QString m_dataFilePath;
    QString m_readableDir;
    QString m_readableBaseName = "expenses";
    std::unique_ptr<FilePicker> m_filePicker;

    QVector<TagDef> m_tags;
    bool m_tagsCustomized = false;
    QVector<Expense> m_expenses;
    QVector<HistoryEntry> m_history;
    int m_undoIndex = 0;

    QDate m_selectedDate = QDate::currentDate();
    QString m_scope = "week";
    QString m_breakdownScope = "month";
    QString m_searchQuery;

    QString m_currencySymbol = "$";
    int m_currencyDecimals = 2;
    qint64 m_monthlyBudgetCents = 0;
    bool m_weekStartsSunday = false;
    QString m_appLanguage;

    QVariantList m_filteredExpenses;
    qint64 m_filteredSumCents = 0;
    QVariantList m_weekDailySeries;
    QVariantList m_monthCalendarCells;
    QVariantList m_categoryBreakdown;
    QVariantList m_frequentExpenses;

    QString m_statusMessage;
    bool m_statusIsError = false;
};
