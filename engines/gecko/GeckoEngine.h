#pragma once

#include "engines/api/IBrowserEngine.h"

namespace Kestrel {

/**
 * Gecko adapter placeholder with no rendering path.
 *
 * No supported Linux Gecko embedding API exists. This adapter advertises that
 * clearly instead of returning fake pages. See docs/GECKO-RESEARCH.md.
 */
class GeckoEngine : public IBrowserEngine
{
public:
    QString id() const override { return QStringLiteral("gecko"); }
    QString displayName() const override { return QStringLiteral("Gecko"); }
    QString version() const override { return {}; }

    bool isAvailable(QString *reason = nullptr) const override
    {
        if (reason) {
            *reason = QStringLiteral(
                "No supported Linux Gecko embedding path. Research spike required.");
        }
        return false;
    }

    EngineCapabilities capabilities() const override
    {
        return EngineCapabilities::none();
    }

    bool initialize(const EngineInitOptions &, QString *errorMessage = nullptr) override
    {
        if (errorMessage) {
            *errorMessage = QStringLiteral(
                "Gecko is not integrated in this build. See docs/GECKO-RESEARCH.md.");
        }
        return false;
    }

    IBrowserPage *createPage(QObject *parent = nullptr) override
    {
        Q_UNUSED(parent);
        return nullptr;
    }

    QVariantMap info() const override
    {
        QVariantMap map = IBrowserEngine::info();
        map.insert(QStringLiteral("researchDocument"),
                   QStringLiteral("docs/GECKO-RESEARCH.md"));
        map.insert(QStringLiteral("implemented"), false);
        return map;
    }
};

} // namespace Kestrel
