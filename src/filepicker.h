#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <functional>

// Abstract file picker behind which PortalFilePicker uses xdg-desktop-portal
// and unit tests can inject a deterministic fake picker.
class FilePicker : public QObject {
    Q_OBJECT

public:
    using Callback = std::function<void(const QString &localPath)>;

    explicit FilePicker(QObject *parent = nullptr) : QObject(parent) {}
    ~FilePicker() override = default;

    virtual void openFile(const QString &title, const QStringList &globs, Callback callback) = 0;
    virtual void saveFile(const QString &title, const QString &suggestedName, const QStringList &globs,
                          Callback callback) = 0;
};
