// Theme watching follows Omacut (MIT, David Heinemeier Hansson).
#include "theme.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStandardPaths>
#include <cmath>

namespace {

QColor withAlpha(const QString &hex, qreal alpha) {
    QColor c(hex);
    c.setAlphaF(static_cast<float>(alpha));
    return c;
}

QColor blendColor(const QString &aHex, const QString &bHex, qreal t) {
    const QColor a(aHex);
    const QColor b(bHex);
    return QColor::fromRgbF(
        static_cast<float>(a.redF() + (b.redF() - a.redF()) * t),
        static_cast<float>(a.greenF() + (b.greenF() - a.greenF()) * t),
        static_cast<float>(a.blueF() + (b.blueF() - a.blueF()) * t),
        1.0f);
}

QString resolveStateHome() {
    const QString env = qEnvironmentVariable("XDG_STATE_HOME");
    return env.isEmpty() ? QDir::homePath() + "/.local/state" : QDir::cleanPath(env);
}

} // namespace

Theme::Theme(const QString &directory, QObject *parent, const QString &hyprctl, const QString &togglesDirectory)
    : QObject(parent),
      m_directory(directory.isEmpty() ? resolveStateHome() + "/omarchy/current" : directory),
      m_togglesDirectory(!togglesDirectory.isEmpty()
                             ? togglesDirectory
                             : (directory.isEmpty() ? resolveStateHome() + "/omarchy/toggles/hypr"
                                                    : directory + "/toggles/hypr")) {
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(80);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_debounce.start(); });
    connect(&m_debounce, &QTimer::timeout, this, &Theme::reload);

    // Corners follow Hyprland's effective rounding, which themes and personal
    // overrides can both set, so ask hyprctl rather than reading its config.
    // Without Hyprland the corners stay sharp, like Omarchy's default.
    m_hyprctl = !hyprctl.isEmpty() ? hyprctl
              : directory.isEmpty() && !qEnvironmentVariableIsEmpty("HYPRLAND_INSTANCE_SIGNATURE")
                  ? QStandardPaths::findExecutable("hyprctl") : QString();
    m_roundingTimeout.setSingleShot(true);
    m_roundingTimeout.setInterval(500);
    connect(&m_roundingTimeout, &QTimer::timeout, &m_roundingProcess, &QProcess::kill);
    connect(&m_roundingProcess, &QProcess::errorOccurred, this, [this] { m_roundingTimeout.stop(); });
    connect(&m_roundingProcess, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        m_roundingTimeout.stop();
        const auto value = QJsonDocument::fromJson(m_roundingProcess.readAllStandardOutput()).object().value("int");
        if (code != 0 || status != QProcess::NormalExit || !value.isDouble() || value.toInt(-1) < 0)
            return;
        if (value.toInt() != m_radius) {
            m_radius = value.toInt();
            emit changed();
        }
    });
    m_roundingPoll.setInterval(1000);
    connect(&m_roundingPoll, &QTimer::timeout, this, &Theme::refreshRounding);
    if (!m_hyprctl.isEmpty())
        m_roundingPoll.start();
    reload();
}

Theme::~Theme() {
    if (m_roundingProcess.state() != QProcess::NotRunning) {
        m_roundingProcess.kill();
        m_roundingProcess.waitForFinished(1000);
    }
}

void Theme::refreshRounding() {
    if (m_hyprctl.isEmpty() || m_roundingProcess.state() != QProcess::NotRunning)
        return;
    m_roundingProcess.start(m_hyprctl, {"-j", "getoption", "decoration:rounding"});
    m_roundingTimeout.start();
}

QHash<QString, QString> Theme::readPalette(const QString &path, QString *modeOut) {
    QHash<QString, QString> colors;
    QString mode = "dark";

    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        const QString text = QString::fromUtf8(file.readAll());
        static const QRegularExpression colorRe(
            R"re(^\s*([a-z_]+)\s*=\s*["'](#[0-9a-fA-F]{6})["'])re",
            QRegularExpression::MultilineOption);
        auto it = colorRe.globalMatch(text);
        while (it.hasNext()) {
            const auto match = it.next();
            colors.insert(match.captured(1), match.captured(2));
        }

        static const QRegularExpression modeRe(
            R"re(^\s*mode\s*=\s*["'](dark|light)["'])re",
            QRegularExpression::MultilineOption);
        const auto modeMatch = modeRe.match(text);
        if (modeMatch.hasMatch())
            mode = modeMatch.captured(1);
    }

    if (modeOut)
        *modeOut = mode;
    return colors;
}

QString Theme::readAccent(const QString &path) {
    const auto palette = readPalette(path);
    return palette.value("accent", "#FFD60A");
}

QString Theme::colorOr(const QString &key, const QString &fallback) const {
    return m_palette.value(key, fallback);
}

QString Theme::readTransparencyMode(const QString &togglesDirectory) {
    if (QFileInfo::exists(togglesDirectory + "/window-glassy.lua"))
        return "glassy";
    if (QFileInfo::exists(togglesDirectory + "/window-opaque.lua"))
        return "opaque";
    return "transparent";
}

QColor Theme::windowSurface() const {
    if (!isGlassy())
        return QColor(darkerBackground());
    return withAlpha(isLight() ? background() : darkBackground(), surfaceOpacity());
}

QColor Theme::windowTopSheen() const {
    if (!isGlassy())
        return QColor(darkerBackground());
    return withAlpha(isLight() ? lighterBackground() : background(), isLight() ? 0.76 : 0.62);
}

QColor Theme::panelSurface() const {
    if (!isGlassy())
        return QColor(darkBackground());
    return withAlpha(isLight() ? lighterBackground() : background(), isLight() ? 0.62 : 0.44);
}

QColor Theme::elevatedSurface() const {
    if (!isGlassy())
        return QColor(background());
    return withAlpha(isLight() ? lighterBackground() : background(), isLight() ? 0.70 : 0.52);
}

QColor Theme::insetSurface() const {
    if (!isGlassy())
        return QColor(darkerBackground());
    return withAlpha(darkerBackground(), isLight() ? 0.52 : 0.46);
}

QColor Theme::rowSurface() const {
    if (!isGlassy())
        return QColor(darkBackground());
    return withAlpha(isLight() ? background() : darkBackground(), isLight() ? 0.56 : 0.40);
}

QColor Theme::rowSelectedSurface() const {
    if (!isGlassy()) {
        const QColor bg(background());
        return isLight() ? bg.darker(104) : bg.lighter(115);
    }
    return withAlpha(isLight() ? selection() : lighterBackground(), 0.64);
}

QColor Theme::dialogSurface() const {
    if (!isGlassy())
        return QColor(background());
    return withAlpha(background(), isLight() ? 0.94 : 0.93);
}

QColor Theme::toastSurface() const {
    if (!isGlassy())
        return QColor(lighterBackground());
    return withAlpha(lighterBackground(), isLight() ? 0.94 : 0.92);
}

QColor Theme::scrimSurface() const {
    return withAlpha("#000000", isGlassy() ? (isLight() ? 0.40 : 0.56) : 0.65);
}

QColor Theme::panelBorder() const {
    return withAlpha(foreground(), isGlassy() ? (isLight() ? 0.16 : 0.14) : 0.08);
}

QColor Theme::elevatedBorder() const {
    return withAlpha(foreground(), isGlassy() ? (isLight() ? 0.20 : 0.18) : 0.10);
}

QColor Theme::dialogBorder() const {
    return withAlpha(foreground(), isGlassy() ? (isLight() ? 0.24 : 0.22) : 0.14);
}

QColor Theme::mutedForeground() const {
    if (!isGlassy())
        return QColor(darkForeground());
    return blendColor(darkForeground(), lightForeground(), isLight() ? 0.35 : 0.48);
}

// Black or white, whichever reads on the accent (WCAG relative luminance).
QString Theme::accentForeground() const {
    const QColor c(accent());
    auto linear = [](double v) { return v <= .04045 ? v / 12.92 : std::pow((v + .055) / 1.055, 2.4); };
    const double luminance = .2126 * linear(c.redF()) + .7152 * linear(c.greenF()) + .0722 * linear(c.blueF());
    return luminance > .179 ? "black" : "white";
}

void Theme::reload() {
    refreshRounding();
    const auto paths = m_watcher.files() + m_watcher.directories();
    if (!paths.isEmpty())
        m_watcher.removePaths(paths);

    // A theme or window-opacity toggle switch replaces symlinks and files, so
    // watch parents too and re-arm after every change. Watching the nearest
    // existing ancestor lets live toggles apply without restarting the app.
    QStringList candidates;
    auto addWatchTargets = [&](const QString &root, const QStringList &targets) {
        QString ancestor = root;
        while (!QFileInfo::exists(ancestor) && ancestor != "/")
            ancestor = QFileInfo(ancestor).absolutePath();
        candidates << ancestor << QFileInfo(ancestor).absolutePath() << root << targets;
    };
    addWatchTargets(m_directory, {m_directory + "/theme", m_directory + "/theme/colors.toml"});
    addWatchTargets(m_togglesDirectory,
                    {m_togglesDirectory + "/window-glassy.lua", m_togglesDirectory + "/window-opaque.lua"});
    candidates.removeDuplicates();
    for (const auto &path : candidates)
        if (QFileInfo::exists(path))
            m_watcher.addPath(path);

    QString mode = "dark";
    const auto palette = readPalette(m_directory + "/theme/colors.toml", &mode);
    const QString transparencyMode = readTransparencyMode(m_togglesDirectory);
    if (palette != m_palette || mode != m_mode || transparencyMode != m_transparencyMode) {
        m_palette = palette;
        m_mode = mode;
        m_transparencyMode = transparencyMode;
        emit changed();
    }
}
