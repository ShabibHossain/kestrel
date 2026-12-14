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
 */
class MotionManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled NOTIFY motionChanged)
    Q_PROPERTY(bool reduceMotion READ reduceMotion NOTIFY motionChanged)
    Q_PROPERTY(double speed READ speed NOTIFY motionChanged)
    Q_PROPERTY(QVariantMap durations READ durations NOTIFY motionChanged)
    Q_PROPERTY(QVariantMap curves READ curves NOTIFY motionChanged)
    Q_PROPERTY(QVariantMap springs READ springs NOTIFY motionChanged)

public:
    explicit MotionManager(SettingsService *settings, QObject *parent = nullptr);

    bool initialize(ThemeManager *themeManager, QString *errorMessage = nullptr);

    bool enabled() const { return m_enabled; }
    bool reduceMotion() const { return m_reduceMotion; }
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
    SettingsService *m_settings = nullptr;
    ThemeManager *m_themeManager = nullptr;
    bool m_enabled = true;
    bool m_reduceMotion = false;
    double m_speed = 1.0;
    QVariantMap m_durations;
    QVariantMap m_curves;
    QVariantMap m_springs;
};

} // namespace Kestrel
