#pragma once

#include "filepicker.h"

#include <QMetaType>
#include <QVariantMap>

struct PortalFilterRule {
    uint type = 0;
    QString pattern;
};

struct PortalFilter {
    QString label;
    QList<PortalFilterRule> rules;
};

Q_DECLARE_METATYPE(PortalFilterRule)
Q_DECLARE_METATYPE(PortalFilter)

// Portal file chooser pattern following Omacut (MIT, David Heinemeier Hansson).
class PortalFilePicker : public FilePicker {
    Q_OBJECT

public:
    explicit PortalFilePicker(QObject *parent = nullptr);

    void openFile(const QString &title, const QStringList &globs, Callback callback) override;
    void saveFile(const QString &title, const QString &suggestedName, const QStringList &globs,
                  Callback callback) override;

private slots:
    void onPortalResponse(uint response, const QVariantMap &results);

private:
    void invokePortal(const QString &method, const QString &title, const QVariantMap &extraOptions,
                      const QStringList &globs, Callback callback);

    Callback m_pendingCallback;
    QString m_activeRequestPath;
    int m_counter = 0;
};
