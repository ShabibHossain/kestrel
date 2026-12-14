#pragma once

#include "engines/api/EngineTypes.h"

#include <QString>
#include <QVariantMap>

namespace Kestrel {

class IBrowserPage;

/**
 * A rendering engine integration.
 *
 * Engines are created and owned by the application composition root, then
 * registered with EngineManager. An engine must never weaken OS/browser
 * sandboxing, and it must report unavailable honestly instead of returning a
 * non-functional page.
 */
class IBrowserEngine
{
public:
    virtual ~IBrowserEngine() = default;

    virtual QString id() const = 0;
    virtual QString displayName() const = 0;
    virtual QString version() const = 0;

    virtual bool isAvailable(QString *reason = nullptr) const = 0;
    virtual EngineCapabilities capabilities() const = 0;
    virtual bool initialize(const EngineInitOptions &options,
                            QString *errorMessage = nullptr) = 0;

    virtual IBrowserPage *createPage(QObject *parent = nullptr) = 0;

    virtual QVariantMap info() const
    {
        return {
            {QStringLiteral("id"), id()},
            {QStringLiteral("name"), displayName()},
            {QStringLiteral("version"), version()},
        };
    }
};

} // namespace Kestrel
