#pragma once

#include "engines/api/IBrowserEngine.h"

#include <QObject>
#include <QString>

class QQmlEngine;

namespace Kestrel {

class ChromiumPage;

/**
 * Chromium adapter backed by Qt WebEngine.
 *
 * One ChromiumEngine owns one persistent WebEngineProfile and creates pages on
 * demand. The Chromium sandbox, process isolation, and site isolation are left
 * at their defaults.
 */
class ChromiumEngine : public QObject, public IBrowserEngine
{
    Q_OBJECT

public:
    explicit ChromiumEngine(QQmlEngine *qmlEngine, QObject *parent = nullptr);
    ~ChromiumEngine() override;

    QString id() const override { return QStringLiteral("chromium"); }
    QString displayName() const override { return QStringLiteral("Chromium"); }
    QString version() const override;

    bool isAvailable(QString *reason = nullptr) const override;
    EngineCapabilities capabilities() const override;
    bool initialize(const EngineInitOptions &options,
                    QString *errorMessage = nullptr) override;
    IBrowserPage *createPage(QObject *parent = nullptr) override;
    QVariantMap info() const override;

    QQmlEngine *qmlEngine() const { return m_qmlEngine; }
    QObject *profileObject() const { return m_profile; }
    bool isInitialized() const { return m_initialized; }

private:
    QQmlEngine *m_qmlEngine = nullptr;
    QObject *m_profile = nullptr;
    QString m_profileDataDir;
    QString m_initializationError;
    bool m_initialized = false;
};

} // namespace Kestrel
