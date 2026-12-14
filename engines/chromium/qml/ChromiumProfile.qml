import QtWebEngine

/*
 * One persistent WebEngineProfile per Kestrel profile.
 *
 * Paths and storage name are supplied by ChromiumEngine before the first view
 * is created. Chromium's sandbox and default site isolation remain enabled.
 */
WebEngineProfile {
    offTheRecord: false
    httpCacheType: WebEngineProfile.DiskHttpCache
    persistentCookiesPolicy: WebEngineProfile.ForcePersistentCookies
    persistentPermissionsPolicy: WebEngineProfile.AskEveryTime
}
