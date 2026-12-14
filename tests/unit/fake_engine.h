#pragma once

#include "engines/api/IBrowserEngine.h"
#include "engines/api/IBrowserPage.h"

#include <QUrl>
#include <QVariant>

namespace Kestrel {

/**
 * Minimal in-process engine used by tab tests. It records navigation and
 * exposes the same normalized signals a real adapter does; it deliberately
 * implements no rendering and is never registered in the application.
 */
class FakePage : public IBrowserPage
{
    Q_OBJECT

public:
    explicit FakePage(QObject *parent = nullptr)
        : IBrowserPage(parent)
    {
    }

    void navigate(const QUrl &url) override
    {
        m_url = url;
        emit urlChanged(url);
        emit titleChanged(url.host());
        emit loadingChanged(true);
        emit loadProgressChanged(50);
        emit loadingChanged(false);
        emit loadFinished(true, QString());
    }

    void goBack() override { ++backCount; }
    void goForward() override { ++forwardCount; }
    void reload() override { ++reloadCount; }
    void stop() override { ++stopCount; }

    QUrl url() const override { return m_url; }
    QString title() const override { return m_url.host(); }
    QUrl iconUrl() const override { return {}; }
    bool isLoading() const override { return false; }
    int loadProgress() const override { return 100; }
    bool canGoBack() const override { return false; }
    bool canGoForward() const override { return false; }

    void setZoomFactor(double factor) override { m_zoom = factor; }
    double zoomFactor() const override { return m_zoom; }
    void runJavaScript(const QString &, ScriptCallback) override {}
    QQuickItem *view() const override { return nullptr; }

    int backCount = 0;
    int forwardCount = 0;
    int reloadCount = 0;
    int stopCount = 0;

private:
    QUrl m_url;
    double m_zoom = 1.0;
};

class FakeEngine : public IBrowserEngine
{
public:
    QString id() const override { return QStringLiteral("fake"); }
    QString displayName() const override { return QStringLiteral("Fake Engine"); }
    QString version() const override { return QStringLiteral("0.0-test"); }
    bool isAvailable(QString *) const override { return true; }
    EngineCapabilities capabilities() const override { return EngineCapabilities::none(); }

    bool initialize(const EngineInitOptions &, QString *) override
    {
        m_initialized = true;
        return true;
    }

    IBrowserPage *createPage(QObject *parent) override
    {
        if (!m_initialized)
            return nullptr;
        ++createdPages;
        return new FakePage(parent);
    }

    bool m_initialized = false;
    int createdPages = 0;
};

} // namespace Kestrel
