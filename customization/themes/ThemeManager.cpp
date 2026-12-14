#include "customization/themes/ThemeManager.h"

#include "services/settings/SettingsService.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>

namespace Kestrel {

namespace {
const QStringList kRequiredColors = {
    QStringLiteral("bg"),
    QStringLiteral("surface"),
    QStringLiteral("surfaceRaised"),
    QStringLiteral("chrome"),
    QStringLiteral("chromeElevated"),
    QStringLiteral("field"),
    QStringLiteral("textPrimary"),
    QStringLiteral("textSecondary"),
    QStringLiteral("textMuted"),
    QStringLiteral("textInverted"),
    QStringLiteral("border"),
    QStringLiteral("borderStrong"),
    QStringLiteral("divider"),
    QStringLiteral("focusRing"),
    QStringLiteral("accent"),
    QStringLiteral("accentHover"),
    QStringLiteral("accentSoft"),
    QStringLiteral("onAccent"),
    QStringLiteral("danger"),
    QStringLiteral("warning"),
    QStringLiteral("success"),
    QStringLiteral("tabActive"),
    QStringLiteral("tabHover"),
    QStringLiteral("tabInactive"),
    QStringLiteral("tabText"),
    QStringLiteral("overlay"),
    QStringLiteral("scrim"),
    QStringLiteral("shadowColor"),
};

const QStringList kRequiredNumbers = {
    QStringLiteral("radiusSm"),       QStringLiteral("radiusMd"),
    QStringLiteral("radiusLg"),       QStringLiteral("radiusPill"),
    QStringLiteral("spaceXs"),        QStringLiteral("spaceSm"),
    QStringLiteral("spaceMd"),        QStringLiteral("spaceLg"),
    QStringLiteral("spaceXl"),        QStringLiteral("fontSizeXs"),
    QStringLiteral("fontSizeSm"),     QStringLiteral("fontSizeBase"),
    QStringLiteral("fontSizeMd"),     QStringLiteral("fontSizeLg"),
    QStringLiteral("fontSizeXl"),     QStringLiteral("fontSizeDisplay"),
    QStringLiteral("fontWeightRegular"), QStringLiteral("fontWeightMedium"),
    QStringLiteral("fontWeightSemibold"), QStringLiteral("shadowBlur"),
    QStringLiteral("shadowOffsetY"), QStringLiteral("motionDurationInstant"),
    QStringLiteral("motionDurationFast"), QStringLiteral("motionDurationNormal"),
    QStringLiteral("motionDurationSlow"),
};

const QStringList kRequiredCurves = {
    QStringLiteral("motionCurveStandard"),
    QStringLiteral("motionCurveEmphasized"),
    QStringLiteral("motionCurveExit"),
};

const QStringList kRequiredSprings = {
    QStringLiteral("motionSpringTabs"),
    QStringLiteral("motionSpringPanel"),
};

bool isColorToken(const QVariant &value)
{
    return value.metaType().id() == QMetaType::QString
        && QColor::isValidColorName(value.toString());
}

QString rgbaString(const QColor &color, int alpha)
{
    // QML's color type parses #AARRGGBB, not CSS rgba() functions. Emitting the
    // hex form keeps accentSoft valid when the accent is overridden at runtime.
    QColor result = color;
    result.setAlpha(qBound(0, alpha, 255));
    return result.name(QColor::HexArgb);
}
} // namespace

ThemeManager::ThemeManager(SettingsService *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
}

void ThemeManager::connectSettings()
{
    if (!m_settings)
        return;
    connect(m_settings, &SettingsService::changed, this,
            [this](const QString &key, const QVariant &value) {
                if (key == QStringLiteral("theme")) {
                    const QString id = value.toString();
                    if (m_themes.contains(id))
                        applyTheme(id);
                } else if (key == QStringLiteral("accentColor")) {
                    applyTheme(m_activeId);
                }
            });
}

bool ThemeManager::initialize(const QString &bundledDir, const QString &userDir,
                              QString *errorMessage)
{
    m_themes.clear();
    m_order.clear();
    m_issues.clear();

    loadDirectory(bundledDir, false);
    if (!userDir.isEmpty()) {
        QDir().mkpath(userDir);
        loadDirectory(userDir, true);
    }

    if (m_themes.isEmpty()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("No valid themes found in %1").arg(bundledDir);
        return false;
    }

    connectSettings();

    QString requested = m_settings
        ? m_settings->value(QStringLiteral("theme")).toString()
        : QString();
    if (!m_themes.contains(requested))
        requested = m_order.first();

    m_initialized = true;
    applyTheme(requested);
    emit availableThemesChanged();
    emit issuesChanged();
    return true;
}

void ThemeManager::loadDirectory(const QString &directory, bool userThemes)
{
    QDir dir(directory);
    if (!dir.exists()) {
        if (userThemes)
            return;
        addIssue(QStringLiteral("Theme directory does not exist: %1").arg(directory));
        return;
    }
    const QStringList files = dir.entryList({QStringLiteral("*.json")}, QDir::Files,
                                            QDir::Name);
    for (const QString &file : files)
        loadFile(dir.filePath(file), userThemes);
}

bool ThemeManager::loadFile(const QString &filePath, bool userThemes)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        addIssue(QStringLiteral("%1: %2").arg(filePath, file.errorString()));
        return false;
    }
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        addIssue(QStringLiteral("%1: %2").arg(filePath, parseError.errorString()));
        return false;
    }

    const QJsonObject root = doc.object();
    Theme theme;
    theme.id = root.value(QStringLiteral("id")).toString();
    theme.name = root.value(QStringLiteral("name")).toString();
    theme.variant = root.value(QStringLiteral("variant")).toString();
    theme.author = root.value(QStringLiteral("author")).toString();
    theme.description = root.value(QStringLiteral("description")).toString();
    theme.sourcePath = filePath;
    theme.tokens = root.value(QStringLiteral("tokens")).toObject().toVariantMap();

    if (root.value(QStringLiteral("schemaVersion")).toInt() != 1) {
        addIssue(QStringLiteral("%1: unsupported schemaVersion").arg(filePath));
        return false;
    }
    if (theme.id.isEmpty() || theme.name.isEmpty()) {
        addIssue(QStringLiteral("%1: theme id and name are required").arg(filePath));
        return false;
    }
    if (theme.variant != QStringLiteral("light")
        && theme.variant != QStringLiteral("dark")) {
        addIssue(QStringLiteral("%1: variant must be 'light' or 'dark'").arg(filePath));
        return false;
    }

    QString validationError;
    if (!validateTheme(theme, &validationError)) {
        addIssue(QStringLiteral("%1 (%2): %3")
                     .arg(theme.name, filePath, validationError));
        return false;
    }

    if (m_themes.contains(theme.id)) {
        // User themes override bundled themes with the same id.
        if (!userThemes) {
            addIssue(QStringLiteral("%1: duplicate theme id '%2' ignored")
                         .arg(filePath, theme.id));
            return false;
        }
    } else {
        m_order.append(theme.id);
    }
    m_themes.insert(theme.id, theme);
    return true;
}

bool ThemeManager::validateTheme(const Theme &theme, QString *errorMessage) const
{
    auto fail = [&](const QString &message) {
        if (errorMessage)
            *errorMessage = message;
        return false;
    };

    for (const QString &token : kRequiredColors) {
        if (!theme.tokens.contains(token))
            return fail(QStringLiteral("missing required color token '%1'").arg(token));
        if (!isColorToken(theme.tokens.value(token)))
            return fail(QStringLiteral("token '%1' is not a color").arg(token));
    }

    for (const QString &token : kRequiredNumbers) {
        if (!theme.tokens.contains(token))
            return fail(QStringLiteral("missing required numeric token '%1'").arg(token));
        const QVariant value = theme.tokens.value(token);
        const int id = value.metaType().id();
        if (id != QMetaType::Int && id != QMetaType::Double
            && id != QMetaType::LongLong) {
            return fail(QStringLiteral("token '%1' is not numeric").arg(token));
        }
        const double number = value.toDouble();
        if (token == QStringLiteral("radiusPill")) {
            if (number < 0 || number > 4096)
                return fail(QStringLiteral("token '%1' is outside 0..4096").arg(token));
        } else if (token.startsWith(QStringLiteral("radius"))
            && (number < 0 || number > 64)) {
            return fail(QStringLiteral("token '%1' is outside 0..64").arg(token));
        }
        if (token.startsWith(QStringLiteral("motionDuration"))
            && (number < 0 || number > 2000)) {
            return fail(QStringLiteral("token '%1' is outside 0..2000ms").arg(token));
        }
        if (token.startsWith(QStringLiteral("fontSize"))
            && (number < 8 || number > 96)) {
            return fail(QStringLiteral("token '%1' is outside 8..96").arg(token));
        }
    }

    const QString family = theme.tokens.value(QStringLiteral("fontFamily")).toString();
    const QString mono = theme.tokens.value(QStringLiteral("fontMono")).toString();
    if (family.isEmpty() || mono.isEmpty())
        return fail(QStringLiteral("fontFamily and fontMono are required"));

    for (const QString &curve : kRequiredCurves) {
        const QVariantList values = theme.tokens.value(curve).toList();
        if (values.size() != 4)
            return fail(QStringLiteral("motion curve '%1' must have 4 points").arg(curve));
        for (const QVariant &value : values) {
            const double number = value.toDouble();
            if (number < -0.1 || number > 1.1)
                return fail(QStringLiteral("motion curve '%1' point outside 0..1").arg(curve));
        }
    }

    for (const QString &springKey : kRequiredSprings) {
        const QVariantMap spring = theme.tokens.value(springKey).toMap();
        if (spring.isEmpty())
            return fail(QStringLiteral("spring '%1' is required").arg(springKey));
        if (spring.value(QStringLiteral("spring")).toDouble() <= 0
            || spring.value(QStringLiteral("damping")).toDouble() <= 0
            || spring.value(QStringLiteral("mass")).toDouble() <= 0) {
            return fail(QStringLiteral("spring '%1' is invalid").arg(springKey));
        }
    }

    return true;
}

QVariantMap ThemeManager::buildTokens(const Theme &theme) const
{
    QVariantMap tokens = theme.tokens;
    tokens.insert(QStringLiteral("id"), theme.id);
    tokens.insert(QStringLiteral("name"), theme.name);
    tokens.insert(QStringLiteral("variant"), theme.variant);

    const QString accentOverride = m_settings
        ? m_settings->value(QStringLiteral("accentColor")).toString()
        : QString();
    QString accentName = tokens.value(QStringLiteral("accent")).toString();
    if (!accentOverride.isEmpty() && QColor::isValidColorName(accentOverride))
        accentName = accentOverride;

    QColor accent(accentName);
    if (accent.isValid()) {
        const bool dark = theme.variant == QStringLiteral("dark");
        QColor hover = accent;
        hover = dark ? hover.lighter(112) : hover.darker(112);
        const int luminance = (accent.red() * 299 + accent.green() * 587
                               + accent.blue() * 114)
            / 1000;
        const QString onAccent = luminance > 150 ? QStringLiteral("#15181C")
                                                 : QStringLiteral("#FFFFFF");
        tokens.insert(QStringLiteral("accent"), accent.name(QColor::HexRgb));
        tokens.insert(QStringLiteral("accentHover"), hover.name(QColor::HexRgb));
        tokens.insert(QStringLiteral("accentSoft"), rgbaString(accent, 32));
        tokens.insert(QStringLiteral("onAccent"), onAccent);
        tokens.insert(QStringLiteral("focusRing"), accent.name(QColor::HexRgb));
    }

    // Present color tokens as QColor values so QML can read channel values and
    // use them directly in gradients and translucent overlays.
    for (auto it = tokens.begin(); it != tokens.end(); ++it) {
        if (it.value().metaType().id() != QMetaType::QString)
            continue;
        const QString candidate = it.value().toString();
        if (!QColor::isValidColorName(candidate))
            continue;
        const QColor color(candidate);
        if (color.isValid())
            it.value() = color;
    }
    return tokens;
}

void ThemeManager::applyTheme(const QString &id)
{
    auto it = m_themes.find(id);
    if (it == m_themes.end())
        return;

    const bool changedId = m_activeId != id;
    m_activeId = id;
    m_tokens = buildTokens(it.value());

    if (m_settings) {
        const QString stored = m_settings->value(QStringLiteral("theme")).toString();
        if (stored != id)
            m_settings->setValue(QStringLiteral("theme"), id);
    }

    if (changedId)
        emit activeThemeChanged();
    emit tokensChanged();
}

bool ThemeManager::setTheme(const QString &id)
{
    if (!m_themes.contains(id)) {
        emit errorOccurred(QStringLiteral("Unknown theme: %1").arg(id));
        return false;
    }
    if (m_settings)
        m_settings->setValue(QStringLiteral("theme"), id);
    applyTheme(id);
    return true;
}

bool ThemeManager::setAccentColor(const QString &color)
{
    if (!color.isEmpty() && !QColor::isValidColorName(color)) {
        emit errorOccurred(QStringLiteral("Invalid accent color: %1").arg(color));
        return false;
    }
    if (!m_settings)
        return false;
    if (!m_settings->setValue(QStringLiteral("accentColor"), color))
        return false;
    applyTheme(m_activeId);
    return true;
}

QVariantList ThemeManager::availableThemes() const
{
    QVariantList result;
    for (const QString &id : m_order) {
        auto it = m_themes.constFind(id);
        if (it == m_themes.constEnd())
            continue;
        const Theme &theme = it.value();
        QVariantMap entry;
        entry.insert(QStringLiteral("id"), theme.id);
        entry.insert(QStringLiteral("name"), theme.name);
        entry.insert(QStringLiteral("variant"), theme.variant);
        entry.insert(QStringLiteral("author"), theme.author);
        entry.insert(QStringLiteral("description"), theme.description);
        entry.insert(QStringLiteral("sourcePath"), theme.sourcePath);
        entry.insert(QStringLiteral("bg"), theme.tokens.value(QStringLiteral("bg")));
        entry.insert(QStringLiteral("surface"),
                     theme.tokens.value(QStringLiteral("surface")));
        entry.insert(QStringLiteral("textPrimary"),
                     theme.tokens.value(QStringLiteral("textPrimary")));
        entry.insert(QStringLiteral("accent"),
                     theme.tokens.value(QStringLiteral("accent")));
        result.append(entry);
    }
    return result;
}

QVariantMap ThemeManager::themeById(const QString &id) const
{
    auto it = m_themes.constFind(id);
    if (it == m_themes.constEnd())
        return {};
    QVariantMap map;
    map.insert(QStringLiteral("id"), it->id);
    map.insert(QStringLiteral("name"), it->name);
    map.insert(QStringLiteral("variant"), it->variant);
    map.insert(QStringLiteral("author"), it->author);
    map.insert(QStringLiteral("description"), it->description);
    map.insert(QStringLiteral("tokens"), it->tokens);
    return map;
}

void ThemeManager::addIssue(const QString &issue)
{
    m_issues.append(issue);
}

} // namespace Kestrel
