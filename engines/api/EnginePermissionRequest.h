#pragma once

#include <QObject>
#include <QString>
#include <QUrl>

namespace Kestrel {

/**
 * Engine-neutral site permission prompt.
 *
 * The engine creates this request, Kestrel's permission service checks the
 * stored decision, and the UI grants or denies. No permission is granted by
 * default and the engine never sees a raw browser-internal object.
 */
class EnginePermissionRequest : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QUrl origin READ origin CONSTANT)
    Q_PROPERTY(QString permissionType READ permissionType CONSTANT)
    Q_PROPERTY(QString displayName READ displayName CONSTANT)
    Q_PROPERTY(bool persistentAllowed READ persistentAllowed CONSTANT)

public:
    explicit EnginePermissionRequest(QObject *parent = nullptr);
    ~EnginePermissionRequest() override;

    virtual QUrl origin() const = 0;
    virtual QString permissionType() const = 0;
    virtual QString displayName() const = 0;
    virtual bool persistentAllowed() const = 0;

    virtual void grant(bool persistent) = 0;
    virtual void deny() = 0;

signals:
    void resolved();
};

} // namespace Kestrel
