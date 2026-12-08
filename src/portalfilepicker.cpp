// Portal file chooser pattern following Omacut (MIT, David Heinemeier Hansson).
#include "portalfilepicker.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QUrl>

static QDBusArgument &operator<<(QDBusArgument &arg, const PortalFilterRule &rule) {
    arg.beginStructure();
    arg << rule.type << rule.pattern;
    arg.endStructure();
    return arg;
}

static const QDBusArgument &operator>>(const QDBusArgument &arg, PortalFilterRule &rule) {
    arg.beginStructure();
    arg >> rule.type >> rule.pattern;
    arg.endStructure();
    return arg;
}

static QDBusArgument &operator<<(QDBusArgument &arg, const PortalFilter &filter) {
    arg.beginStructure();
    arg << filter.label << filter.rules;
    arg.endStructure();
    return arg;
}

static const QDBusArgument &operator>>(const QDBusArgument &arg, PortalFilter &filter) {
    arg.beginStructure();
    arg >> filter.label >> filter.rules;
    arg.endStructure();
    return arg;
}

PortalFilePicker::PortalFilePicker(QObject *parent) : FilePicker(parent) {
    qDBusRegisterMetaType<PortalFilterRule>();
    qDBusRegisterMetaType<QList<PortalFilterRule>>();
    qDBusRegisterMetaType<PortalFilter>();
    qDBusRegisterMetaType<QList<PortalFilter>>();
}

void PortalFilePicker::openFile(const QString &title, const QStringList &globs, Callback callback) {
    invokePortal("OpenFile", title, {}, globs, std::move(callback));
}

void PortalFilePicker::saveFile(const QString &title, const QString &suggestedName, const QStringList &globs,
                                Callback callback) {
    QVariantMap extra;
    if (!suggestedName.isEmpty())
        extra.insert("current_name", suggestedName);
    invokePortal("SaveFile", title, extra, globs, std::move(callback));
}

void PortalFilePicker::invokePortal(const QString &method, const QString &title, const QVariantMap &extraOptions,
                                    const QStringList &globs, Callback callback) {
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        if (callback)
            callback({});
        return;
    }

    if (!m_activeRequestPath.isEmpty()) {
        bus.disconnect("org.freedesktop.portal.Desktop", m_activeRequestPath,
                       "org.freedesktop.portal.Request", "Response",
                       this, SLOT(onPortalResponse(uint,QVariantMap)));
        m_activeRequestPath.clear();
    }

    const QString token = QString("tallybook_%1_%2").arg(QCoreApplication::applicationPid()).arg(++m_counter);
    QString senderPart = bus.baseService();
    senderPart.remove(0, 1);
    senderPart.replace('.', '_');
    const QString predictedPath = QString("/org/freedesktop/portal/desktop/request/%1/%2").arg(senderPart, token);

    m_pendingCallback = std::move(callback);
    m_activeRequestPath = predictedPath;
    bus.connect("org.freedesktop.portal.Desktop", m_activeRequestPath,
                "org.freedesktop.portal.Request", "Response",
                this, SLOT(onPortalResponse(uint,QVariantMap)));

    QVariantMap options = extraOptions;
    options.insert("handle_token", token);
    if (!globs.isEmpty()) {
        PortalFilter filter;
        filter.label = globs.join(", ");
        for (const QString &glob : globs)
            filter.rules.append(PortalFilterRule{0u, glob});
        QList<PortalFilter> filters{filter};
        options.insert("filters", QVariant::fromValue(filters));
    }

    QDBusInterface portal("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                          "org.freedesktop.portal.FileChooser", bus);
    const QDBusReply<QDBusObjectPath> reply = portal.call(method, QString(), title, options);
    if (!reply.isValid()) {
        bus.disconnect("org.freedesktop.portal.Desktop", m_activeRequestPath,
                       "org.freedesktop.portal.Request", "Response",
                       this, SLOT(onPortalResponse(uint,QVariantMap)));
        m_activeRequestPath.clear();
        auto cb = std::move(m_pendingCallback);
        m_pendingCallback = nullptr;
        if (cb)
            cb({});
        return;
    }

    const QString actualPath = reply.value().path();
    if (!actualPath.isEmpty() && actualPath != m_activeRequestPath) {
        bus.disconnect("org.freedesktop.portal.Desktop", m_activeRequestPath,
                       "org.freedesktop.portal.Request", "Response",
                       this, SLOT(onPortalResponse(uint,QVariantMap)));
        m_activeRequestPath = actualPath;
        bus.connect("org.freedesktop.portal.Desktop", m_activeRequestPath,
                    "org.freedesktop.portal.Request", "Response",
                    this, SLOT(onPortalResponse(uint,QVariantMap)));
    }
}

void PortalFilePicker::onPortalResponse(uint response, const QVariantMap &results) {
    if (!m_activeRequestPath.isEmpty()) {
        QDBusConnection::sessionBus().disconnect(
            "org.freedesktop.portal.Desktop", m_activeRequestPath,
            "org.freedesktop.portal.Request", "Response",
            this, SLOT(onPortalResponse(uint,QVariantMap)));
        m_activeRequestPath.clear();
    }

    auto cb = std::move(m_pendingCallback);
    m_pendingCallback = nullptr;
    if (!cb)
        return;

    if (response != 0) {
        cb({});
        return;
    }

    const QStringList uris = results.value("uris").toStringList();
    if (uris.isEmpty()) {
        cb({});
        return;
    }
    cb(QUrl(uris.first()).toLocalFile());
}
