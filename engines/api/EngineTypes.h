#pragma once

#include <QString>
#include <QVariantMap>

namespace Kestrel {

/**
 * Declared capabilities of an engine implementation.
 *
 * UI must consult these flags instead of assuming Chromium. An engine that
 * cannot provide a feature reports false and the corresponding action is
 * hidden or disabled, never faked.
 */
struct EngineCapabilities {
    bool javaScript = false;
    bool downloads = false;
    bool permissions = false;
    bool persistentProfiles = false;
    bool devTools = false;
    bool siteIsolation = false;
    bool findInPage = false;
    bool printToPdf = false;
    bool fullScreen = false;

    QVariantMap toVariantMap() const
    {
        return {
            {QStringLiteral("javaScript"), javaScript},
            {QStringLiteral("downloads"), downloads},
            {QStringLiteral("permissions"), permissions},
            {QStringLiteral("persistentProfiles"), persistentProfiles},
            {QStringLiteral("devTools"), devTools},
            {QStringLiteral("siteIsolation"), siteIsolation},
            {QStringLiteral("findInPage"), findInPage},
            {QStringLiteral("printToPdf"), printToPdf},
            {QStringLiteral("fullScreen"), fullScreen},
        };
    }

    static EngineCapabilities none() { return {}; }
};

struct EngineInitOptions {
    QString profileDataDir;
    QString profileId;
    QString profileName;
    QString applicationVersion;
};

} // namespace Kestrel
