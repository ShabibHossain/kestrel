#include "engines/chromium/ChromiumPermissionRequest.h"

namespace Kestrel {

ChromiumPermissionRequest::ChromiumPermissionRequest(const QWebEnginePermission &permission,
                                                     QObject *parent)
    : EnginePermissionRequest(parent)
    , m_permission(permission)
{
}

ChromiumPermissionRequest::~ChromiumPermissionRequest()
{
    // An unresolved request must fail closed, not remain pending forever.
    if (!m_resolved && m_permission.isValid())
        m_permission.deny();
}

QUrl ChromiumPermissionRequest::origin() const
{
    return m_permission.origin();
}

QString ChromiumPermissionRequest::permissionType() const
{
    return typeName(m_permission.permissionType());
}

QString ChromiumPermissionRequest::displayName() const
{
    return displayNameFor(m_permission.permissionType());
}

bool ChromiumPermissionRequest::persistentAllowed() const
{
    return QWebEnginePermission::isPersistent(m_permission.permissionType());
}

void ChromiumPermissionRequest::grant(bool persistent)
{
    Q_UNUSED(persistent);
    if (m_resolved || !m_permission.isValid())
        return;
    m_permission.grant();
    m_resolved = true;
    emit resolved();
}

void ChromiumPermissionRequest::deny()
{
    if (m_resolved || !m_permission.isValid())
        return;
    m_permission.deny();
    m_resolved = true;
    emit resolved();
}

QString ChromiumPermissionRequest::typeName(QWebEnginePermission::PermissionType type)
{
    switch (type) {
    case QWebEnginePermission::PermissionType::MediaAudioCapture:
        return QStringLiteral("microphone");
    case QWebEnginePermission::PermissionType::MediaVideoCapture:
        return QStringLiteral("camera");
    case QWebEnginePermission::PermissionType::MediaAudioVideoCapture:
        return QStringLiteral("camera-microphone");
    case QWebEnginePermission::PermissionType::DesktopVideoCapture:
        return QStringLiteral("desktop-video");
    case QWebEnginePermission::PermissionType::DesktopAudioVideoCapture:
        return QStringLiteral("desktop-audio-video");
    case QWebEnginePermission::PermissionType::MouseLock:
        return QStringLiteral("pointer-lock");
    case QWebEnginePermission::PermissionType::Notifications:
        return QStringLiteral("notifications");
    case QWebEnginePermission::PermissionType::Geolocation:
        return QStringLiteral("geolocation");
    case QWebEnginePermission::PermissionType::ClipboardReadWrite:
        return QStringLiteral("clipboard");
    case QWebEnginePermission::PermissionType::LocalFontsAccess:
        return QStringLiteral("local-fonts");
    case QWebEnginePermission::PermissionType::Unsupported:
        return QStringLiteral("unsupported");
    }
    return QStringLiteral("unsupported");
}

QString ChromiumPermissionRequest::displayNameFor(
    QWebEnginePermission::PermissionType type)
{
    switch (type) {
    case QWebEnginePermission::PermissionType::MediaAudioCapture:
        return QStringLiteral("Use your microphone");
    case QWebEnginePermission::PermissionType::MediaVideoCapture:
        return QStringLiteral("Use your camera");
    case QWebEnginePermission::PermissionType::MediaAudioVideoCapture:
        return QStringLiteral("Use your camera and microphone");
    case QWebEnginePermission::PermissionType::DesktopVideoCapture:
        return QStringLiteral("Share your screen");
    case QWebEnginePermission::PermissionType::DesktopAudioVideoCapture:
        return QStringLiteral("Share your screen and audio");
    case QWebEnginePermission::PermissionType::MouseLock:
        return QStringLiteral("Lock your pointer");
    case QWebEnginePermission::PermissionType::Notifications:
        return QStringLiteral("Send notifications");
    case QWebEnginePermission::PermissionType::Geolocation:
        return QStringLiteral("Know your location");
    case QWebEnginePermission::PermissionType::ClipboardReadWrite:
        return QStringLiteral("Read and write the clipboard");
    case QWebEnginePermission::PermissionType::LocalFontsAccess:
        return QStringLiteral("Use your local fonts");
    case QWebEnginePermission::PermissionType::Unsupported:
        return QStringLiteral("Use an unsupported feature");
    }
    return QStringLiteral("Use a browser feature");
}

} // namespace Kestrel
