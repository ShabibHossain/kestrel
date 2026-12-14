#pragma once

#include "engines/api/EnginePermissionRequest.h"

#include <QWebEnginePermission>

namespace Kestrel {

/** Adapts Qt WebEngine's value-type permission to a negotiable request object. */
class ChromiumPermissionRequest : public EnginePermissionRequest
{
    Q_OBJECT

public:
    explicit ChromiumPermissionRequest(const QWebEnginePermission &permission,
                                       QObject *parent = nullptr);
    ~ChromiumPermissionRequest() override;

    QUrl origin() const override;
    QString permissionType() const override;
    QString displayName() const override;
    bool persistentAllowed() const override;

    void grant(bool persistent) override;
    void deny() override;

    static QString typeName(QWebEnginePermission::PermissionType type);
    static QString displayNameFor(QWebEnginePermission::PermissionType type);

private:
    QWebEnginePermission m_permission;
    bool m_resolved = false;
};

} // namespace Kestrel
