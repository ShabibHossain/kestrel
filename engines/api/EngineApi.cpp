#include "engines/api/EngineDownloadRequest.h"
#include "engines/api/EnginePermissionRequest.h"
#include "engines/api/IBrowserPage.h"

namespace Kestrel {

EngineDownloadRequest::EngineDownloadRequest(QObject *parent)
    : QObject(parent)
{
}

EngineDownloadRequest::~EngineDownloadRequest() = default;

EnginePermissionRequest::EnginePermissionRequest(QObject *parent)
    : QObject(parent)
{
}

EnginePermissionRequest::~EnginePermissionRequest() = default;

IBrowserPage::IBrowserPage(QObject *parent)
    : QObject(parent)
{
}

IBrowserPage::~IBrowserPage() = default;

} // namespace Kestrel
