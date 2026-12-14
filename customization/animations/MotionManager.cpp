#include "customization/animations/MotionManager.h"

#include "customization/themes/ThemeManager.h"
#include "services/settings/SettingsService.h"

#include <QtMath>

namespace Kestrel {

MotionManager::MotionManager(SettingsService *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    if (m_settings) {
        connect(m_settings, &SettingsService::changed, this,
                [this](const QString &key, const QVariant &) {
                    if (key == QStringLiteral("animationsEnabled")
                        || key == QStringLiteral("animationSpeed")
                        || key == QStringLiteral("reduceMotion")
                        || key == QStringLiteral("animateTabs")
                        || key == QStringLiteral("animatePanels")
                        || key == QStringLiteral("animateMenus")
                        || key == QStringLiteral("animateHover")) {
                        rebuild();
                    }
                });
    }
}

bool MotionManager::initialize(ThemeManager *themeManager, QString *errorMessage)
{
    m_themeManager = themeManager;
    if (!m_themeManager) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Motion requires a theme manager");
        return false;
    }
    connect(m_themeManager, &ThemeManager::tokensChanged,
            this, &MotionManager::rebuild);
    rebuild();
    return true;
}

bool MotionManager::settingBool(const QString &key, bool fallback) const
{
    if (!m_settings)
        return fallback;
    const QVariant value = m_settings->value(key);
    return value.isValid() ? value.toBool() : fallback;
}

void MotionManager::rebuild()
{
    if (!m_themeManager || m_themeManager->tokens().isEmpty()) {
        if (m_durations.isEmpty()) {
            m_durations = {
                {QStringLiteral("instant"), 0},
                {QStringLiteral("fast"), 120},
                {QStringLiteral("normal"), 200},
                {QStringLiteral("slow"), 320},
                {QStringLiteral("hover"), 110},
                {QStringLiteral("tab"), 180},
                {QStringLiteral("panel"), 260},
                {QStringLiteral("menu"), 140},
            };
        }
        emit motionChanged();
        return;
    }

    const QVariantMap tokens = m_themeManager->tokens();
    m_enabled = settingBool(QStringLiteral("animationsEnabled"), true);
    m_reduceMotion = settingBool(QStringLiteral("reduceMotion"), false);
    m_tabs = settingBool(QStringLiteral("animateTabs"), true);
    m_panels = settingBool(QStringLiteral("animatePanels"), true);
    m_menus = settingBool(QStringLiteral("animateMenus"), true);
    m_hover = settingBool(QStringLiteral("animateHover"), true);

    const QVariant speedValue = m_settings
        ? m_settings->value(QStringLiteral("animationSpeed")) : QVariant();
    m_speed = speedValue.isValid()
        ? qBound(0.5, speedValue.toDouble(), 2.0) : 1.0;

    const bool animate = m_enabled && !m_reduceMotion;
    auto scaled = [animate, this, &tokens](const QString &token,
                                           double multiplier = 1.0,
                                           bool categoryEnabled = true) {
        if (!animate || !categoryEnabled)
            return 0;
        const double base = tokens.value(token).toDouble();
        return qMax(0, qRound((base * multiplier) / m_speed));
    };

    m_durations = {
        {QStringLiteral("instant"), 0},
        {QStringLiteral("fast"), scaled(QStringLiteral("motionDurationFast"))},
        {QStringLiteral("normal"), scaled(QStringLiteral("motionDurationNormal"))},
        {QStringLiteral("slow"), scaled(QStringLiteral("motionDurationSlow"))},
        {QStringLiteral("hover"),
         scaled(QStringLiteral("motionDurationFast"), 0.9, m_hover)},
        {QStringLiteral("tab"),
         scaled(QStringLiteral("motionDurationNormal"), 0.9, m_tabs)},
        {QStringLiteral("panel"),
         scaled(QStringLiteral("motionDurationSlow"), 1.0, m_panels)},
        {QStringLiteral("menu"),
         scaled(QStringLiteral("motionDurationFast"), 1.15, m_menus)},
    };

    m_curves = {
        {QStringLiteral("standard"),
         tokens.value(QStringLiteral("motionCurveStandard"))},
        {QStringLiteral("emphasized"),
         tokens.value(QStringLiteral("motionCurveEmphasized"))},
        {QStringLiteral("exit"), tokens.value(QStringLiteral("motionCurveExit"))},
    };

    m_springs = {
        {QStringLiteral("tabs"),
         tokens.value(QStringLiteral("motionSpringTabs"))},
        {QStringLiteral("panel"),
         tokens.value(QStringLiteral("motionSpringPanel"))},
    };

    emit motionChanged();
}

void MotionManager::setEnabled(bool enabled)
{
    if (m_settings)
        m_settings->setValue(QStringLiteral("animationsEnabled"), enabled);
    else {
        m_enabled = enabled;
        emit motionChanged();
    }
}

void MotionManager::setReduceMotion(bool reduce)
{
    if (m_settings)
        m_settings->setValue(QStringLiteral("reduceMotion"), reduce);
    else {
        m_reduceMotion = reduce;
        emit motionChanged();
    }
}

void MotionManager::setSpeed(double speed)
{
    if (m_settings)
        m_settings->setValue(QStringLiteral("animationSpeed"), speed);
    else {
        m_speed = speed;
        emit motionChanged();
    }
}

} // namespace Kestrel
