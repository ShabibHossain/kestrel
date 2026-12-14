#include "engines/engine-manager/EngineManager.h"

namespace Kestrel {

EngineManager::EngineManager(QObject *parent)
    : QObject(parent)
{
}

EngineManager::~EngineManager() = default;

void EngineManager::registerEngine(std::unique_ptr<IBrowserEngine> engine)
{
    if (!engine)
        return;
    if (find(engine->id())) {
        emit errorOccurred(QStringLiteral("Engine '%1' is already registered")
                               .arg(engine->id()));
        return;
    }
    if (m_activeId.isEmpty() && engine->isAvailable())
        m_activeId = engine->id();
    m_engines.push_back(std::move(engine));
    emit enginesChanged();
}

IBrowserEngine *EngineManager::find(const QString &id) const
{
    for (const auto &engine : m_engines) {
        if (engine->id() == id)
            return engine.get();
    }
    return nullptr;
}

QVariantList EngineManager::engines() const
{
    QVariantList result;
    for (const auto &engine : m_engines) {
        QString reason;
        const bool available = engine->isAvailable(&reason);
        QVariantMap info = engine->info();
        info.insert(QStringLiteral("available"), available);
        info.insert(QStringLiteral("unavailableReason"), reason);
        info.insert(QStringLiteral("active"), engine->id() == m_activeId);
        info.insert(QStringLiteral("capabilities"),
                    engine->capabilities().toVariantMap());
        result.append(info);
    }
    return result;
}

QString EngineManager::activeEngineId() const
{
    return m_activeId;
}

QVariantMap EngineManager::activeCapabilities() const
{
    IBrowserEngine *engine = activeEngine();
    return engine ? engine->capabilities().toVariantMap() : QVariantMap();
}

IBrowserEngine *EngineManager::activeEngine() const
{
    return find(m_activeId);
}

bool EngineManager::initializeActive(const EngineInitOptions &options,
                                     QString *errorMessage)
{
    m_initOptions = options;
    IBrowserEngine *engine = activeEngine();
    if (!engine) {
        if (errorMessage)
            *errorMessage = QStringLiteral("No rendering engine is active");
        return false;
    }
    QString reason;
    if (!engine->isAvailable(&reason)) {
        if (errorMessage)
            *errorMessage = reason;
        return false;
    }
    if (!engine->initialize(options, errorMessage))
        return false;
    m_initialized = true;
    emit activeEngineChanged();
    return true;
}

bool EngineManager::setActiveEngine(const QString &id, QString *errorMessage)
{
    IBrowserEngine *engine = find(id);
    if (!engine) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Unknown engine: %1").arg(id);
        emit errorOccurred(*errorMessage);
        return false;
    }
    QString reason;
    if (!engine->isAvailable(&reason)) {
        if (errorMessage)
            *errorMessage = reason;
        emit errorOccurred(reason);
        return false;
    }
    if (!m_initOptions.profileDataDir.isEmpty()) {
        if (!engine->initialize(m_initOptions, errorMessage))
            return false;
    }
    m_activeId = id;
    m_initialized = true;
    emit activeEngineChanged();
    return true;
}

bool EngineManager::selectEngine(const QString &id)
{
    QString error;
    if (!setActiveEngine(id, &error)) {
        emit errorOccurred(error);
        return false;
    }
    return true;
}

IBrowserPage *EngineManager::createPage(QObject *parent)
{
    IBrowserEngine *engine = activeEngine();
    if (!engine || !m_initialized)
        return nullptr;
    return engine->createPage(parent);
}

QVariantMap EngineManager::infoFor(const QString &id) const
{
    IBrowserEngine *engine = find(id);
    if (!engine)
        return {};
    QString reason;
    QVariantMap info = engine->info();
    info.insert(QStringLiteral("available"), engine->isAvailable(&reason));
    info.insert(QStringLiteral("unavailableReason"), reason);
    info.insert(QStringLiteral("capabilities"), engine->capabilities().toVariantMap());
    return info;
}

} // namespace Kestrel
