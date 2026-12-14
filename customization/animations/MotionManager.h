#pragma once

#include <QObject>
#include <QVariantMap>

namespace Kestrel {

class SettingsService;
class ThemeManager;

/**
 * Central motion policy. Components read timing from here; they never hardcode
 * animation durations. Disabling motion resolves every duration to zero and
 * reports enabled=false so spring animations can be skipped entirely.
 *
 * Motion is split into independent categories (tabs, panels, menus, hover).
 * Turning one category off resolves only that category's durations to zero;
 * the rest keep animating.
 */
class MotionManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled NOTIFY motionChanged)
    Q_PROPERTY(bool reduceMotion READ reduceMotion NOTIFY motionChanged)
    Q_PROPERTY(bool runAnimations READ runAnimations NOTIFY motionChanged)
    Q_PROPERTY(bool tabAnimations READ tabAnimations NOTIFY motionChanged)
    Q_PROPERTY(bool panelAnimations READ panelAnimations NOTIFY motionChanged)
    Q_PROPERTY(bool menuAnimations READ menuAnimations NOTIFY motionChanged)
    Q_PROPERTY(bool hoverAnimations READ hoverAnimations NOTIFY motionChanged)
    Q_PROPERTY(double speed READ speed NOTIFY motionChanged)
    Q_PROPERTY(QVariantMap durations READ durations NOTIFY motionChanged)
    Q_PROPERTY(QVariantMap curves READ curves NOTIFY motionChanged)
    Q_PROPERTY(QVariantMap springs READ springs NOTIFY motionChanged)

public:
    explicit MotionManager(SettingsService *settings, QObject *parent = nullptr);

    bool initialize(ThemeManager *themeManager, QString *errorMessage = nullptr);

    bool enabled() const { return m_enabled; }
    bool reduceMotion() const { return m_reduceMotion; }
    bool runAnimations() const { return m_enabled && !m_reduceMotion; }
    bool tabAnimations() const { return runAnimations() && m_tabs; }
    bool panelAnimations() const { return runAnimations() && m_panels; }
    bool menuAnimations() const { return runAnimations() && m_menus; }
    bool hoverAnimations() const { return runAnimations() && m_hover; }
    double speed() const { return m_speed; }
    QVariantMap durations() const { return m_durations; }
    QVariantMap curves() const { return m_curves; }
    QVariantMap springs() const { return m_springs; }

    Q_INVOKABLE void setEnabled(bool enabled);
    Q_INVOKABLE void setReduceMotion(bool reduce);
    Q_INVOKABLE void setSpeed(double speed);

    void rebuild();

signals:
    void motionChanged();
    void errorOccurred(const QString &message);

private:
    bool settingBool(const QString &key, bool fallback) const;

    SettingsService *m_settings = nullptr;
    ThemeManager *m_themeManager = nullptr;
    bool m_enabled = true;
    bool m_reduceMotion = false;
    bool m_tabs = true;
    bool m_panels = true;
    bool m_menus = true;
    bool m_hover = true;
    double m_speed = 1.0;
    QVariantMap m_durations;
    QVariantMap m_curves;
    QVariantMap m_springs;
};

} // namespace Kestrel
