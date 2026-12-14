#pragma once

#include "engines/api/IBrowserEngine.h"

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

#include <memory>
#include <vector>

namespace Kestrel {

/**
 * Registry and capability negotiator for rendering engines.
 *
 * The default engine is Chromium. Unavailable engines remain listed so the UI
 * can explain why they cannot be selected; they never masquerade as working.
 */
class EngineManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList engines READ engines NOTIFY enginesChanged)
    Q_PROPERTY(QString activeEngineId READ activeEngineId NOTIFY activeEngineChanged)
    Q_PROPERTY(QVariantMap activeCapabilities READ activeCapabilities NOTIFY activeEngineChanged)

public:
    explicit EngineManager(QObject *parent = nullptr);
    ~EngineManager() override;

    void registerEngine(std::unique_ptr<IBrowserEngine> engine);

    QVariantList engines() const;
    QString activeEngineId() const;
    QVariantMap activeCapabilities() const;
    IBrowserEngine *activeEngine() const;

    bool initializeActive(const EngineInitOptions &options,
                          QString *errorMessage = nullptr);
    bool setActiveEngine(const QString &id, QString *errorMessage = nullptr);
    IBrowserPage *createPage(QObject *parent = nullptr);

    Q_INVOKABLE QVariantMap infoFor(const QString &id) const;
    Q_INVOKABLE bool selectEngine(const QString &id);

signals:
    void enginesChanged();
    void activeEngineChanged();
    void errorOccurred(const QString &message);

private:
    IBrowserEngine *find(const QString &id) const;

    std::vector<std::unique_ptr<IBrowserEngine>> m_engines;
    QString m_activeId;
    EngineInitOptions m_initOptions;
    bool m_initialized = false;
};

} // namespace Kestrel
