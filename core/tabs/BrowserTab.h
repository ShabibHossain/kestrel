#pragma once

#include <QObject>
#include <QQuickItem>
#include <QString>
#include <QUrl>

class QQuickItem;

namespace Kestrel {

class IBrowserPage;

/**
 * One tab's observable state. Owns the engine page (and therefore its QML
 * render item). The tab manager connects engine and store services; the UI
 * only binds properties and invokes navigation actions.
 */
class BrowserTab : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString title READ title NOTIFY titleChanged)
    Q_PROPERTY(QUrl url READ url NOTIFY urlChanged)
    Q_PROPERTY(QUrl iconUrl READ iconUrl NOTIFY iconUrlChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(int loadProgress READ loadProgress NOTIFY loadProgressChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY canGoBackChanged)
    Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY canGoForwardChanged)
    Q_PROPERTY(double zoomFactor READ zoomFactor NOTIFY zoomFactorChanged)
    Q_PROPERTY(bool isNewTab READ isNewTab NOTIFY isNewTabChanged)
    Q_PROPERTY(bool isBookmarked READ isBookmarked NOTIFY isBookmarkedChanged)
    Q_PROPERTY(bool audible READ audible NOTIFY audioChanged)
    Q_PROPERTY(bool muted READ muted NOTIFY audioChanged)
    Q_PROPERTY(bool crashed READ crashed NOTIFY crashedChanged)
    Q_PROPERTY(QString crashReason READ crashReason NOTIFY crashedChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)
    Q_PROPERTY(QQuickItem *view READ view CONSTANT)
    Q_PROPERTY(QObject *page READ page CONSTANT)

public:
    explicit BrowserTab(IBrowserPage *page, QObject *parent = nullptr);
    ~BrowserTab() override;

    QString id() const { return m_id; }
    QString title() const;
    QUrl url() const { return m_url; }
    QUrl iconUrl() const { return m_iconUrl; }
    bool loading() const { return m_loading; }
    int loadProgress() const { return m_loadProgress; }
    bool canGoBack() const { return m_canGoBack; }
    bool canGoForward() const { return m_canGoForward; }
    double zoomFactor() const { return m_zoomFactor; }
    bool isNewTab() const { return m_isNewTab; }
    bool isBookmarked() const { return m_isBookmarked; }
    bool audible() const { return m_audible; }
    bool muted() const { return m_muted; }
    bool crashed() const { return m_crashed; }
    QString crashReason() const { return m_crashReason; }
    QString errorString() const { return m_errorString; }
    QQuickItem *view() const;
    QObject *page() const;

    IBrowserPage *enginePage() const { return m_page; }

    void navigate(const QUrl &url);
    void goBack();
    void goForward();
    void reload();
    void stop();
    void setZoomFactor(double factor);
    void resetToNewTab();
    void setBookmarked(bool bookmarked);
    void setCrashed(const QString &reason);
    Q_INVOKABLE void detachView();

signals:
    void titleChanged();
    void urlChanged();
    void iconUrlChanged();
    void loadingChanged();
    void loadProgressChanged();
    void canGoBackChanged();
    void canGoForwardChanged();
    void zoomFactorChanged();
    void isNewTabChanged();
    void isBookmarkedChanged();
    void audioChanged();
    void crashedChanged();
    void errorStringChanged();
    void loadFinished(bool ok, const QUrl &url, const QString &title);
    void navigationStarted();

private:
    void connectPage();

    IBrowserPage *m_page = nullptr;
    QString m_id;
    QUrl m_url;
    QUrl m_iconUrl;
    QString m_title;
    bool m_loading = false;
    int m_loadProgress = 0;
    bool m_canGoBack = false;
    bool m_canGoForward = false;
    double m_zoomFactor = 1.0;
    bool m_isNewTab = true;
    bool m_isBookmarked = false;
    bool m_audible = false;
    bool m_muted = false;
    bool m_crashed = false;
    QString m_crashReason;
    QString m_errorString;
};

} // namespace Kestrel
