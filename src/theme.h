#pragma once

#include <QFileSystemWatcher>
#include <QHash>
#include <QObject>
#include <QProcess>
#include <QTimer>

class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
    Q_PROPERTY(QString accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)
    Q_PROPERTY(bool isLight READ isLight NOTIFY changed)
    Q_PROPERTY(QString background READ background NOTIFY changed)
    Q_PROPERTY(QString darkBackground READ darkBackground NOTIFY changed)
    Q_PROPERTY(QString darkerBackground READ darkerBackground NOTIFY changed)
    Q_PROPERTY(QString lighterBackground READ lighterBackground NOTIFY changed)
    Q_PROPERTY(QString foreground READ foreground NOTIFY changed)
    Q_PROPERTY(QString lightForeground READ lightForeground NOTIFY changed)
    Q_PROPERTY(QString darkForeground READ darkForeground NOTIFY changed)
    Q_PROPERTY(QString muted READ muted NOTIFY changed)
    Q_PROPERTY(QString selection READ selection NOTIFY changed)
    Q_PROPERTY(QString red READ red NOTIFY changed)
    Q_PROPERTY(QString yellow READ yellow NOTIFY changed)
    Q_PROPERTY(QString orange READ orange NOTIFY changed)
    Q_PROPERTY(QString green READ green NOTIFY changed)
    Q_PROPERTY(QString cyan READ cyan NOTIFY changed)
    Q_PROPERTY(QString blue READ blue NOTIFY changed)
    Q_PROPERTY(QString magenta READ magenta NOTIFY changed)

public:
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr, const QString &hyprctl = {});
    ~Theme() override;

    QString accent() const { return colorOr("accent", "#FFD60A"); }
    QString accentForeground() const;
    int radius() const { return m_radius; }
    bool isLight() const { return m_mode == "light"; }

    QString background() const { return colorOr("background", "#181a20"); }
    QString darkBackground() const { return colorOr("dark_background", "#121419"); }
    QString darkerBackground() const { return colorOr("darker_background", "#0d0e12"); }
    QString lighterBackground() const { return colorOr("lighter_background", "#242834"); }
    QString foreground() const { return colorOr("foreground", "#eceff4"); }
    QString lightForeground() const { return colorOr("light_foreground", "#b4bccb"); }
    QString darkForeground() const { return colorOr("dark_foreground", "#6b7385"); }
    QString muted() const { return colorOr("muted", "#4c566a"); }
    QString selection() const { return colorOr("selection", "#2f3545"); }

    QString red() const { return colorOr("red", "#ef6b73"); }
    QString yellow() const { return colorOr("yellow", "#ebcb8b"); }
    QString orange() const { return colorOr("orange", "#e59866"); }
    QString green() const { return colorOr("green", "#a3be8c"); }
    QString cyan() const { return colorOr("cyan", "#88c0d0"); }
    QString blue() const { return colorOr("blue", "#81a1c1"); }
    QString magenta() const { return colorOr("magenta", "#b48ead"); }

    static QString readAccent(const QString &path);
    static QHash<QString, QString> readPalette(const QString &path, QString *modeOut = nullptr);

signals:
    void changed();

private:
    QString colorOr(const QString &key, const QString &fallback) const;
    void reload();
    void refreshRounding();

    QString m_directory;
    QString m_mode = "dark";
    QHash<QString, QString> m_palette;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QString m_hyprctl;
    int m_radius = 0;
    QProcess m_roundingProcess;
    QTimer m_roundingPoll, m_roundingTimeout;
};
