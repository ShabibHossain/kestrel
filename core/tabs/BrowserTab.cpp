#include "core/tabs/BrowserTab.h"

#include "engines/api/IBrowserPage.h"

#include <QQuickItem>
#include <QUuid>

namespace Kestrel {

BrowserTab::BrowserTab(IBrowserPage *page, QObject *parent)
    : QObject(parent)
    , m_page(page)
    , m_id(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
    if (m_page) {
        m_page->setParent(this);
        connectPage();
    }
}

BrowserTab::~BrowserTab()
{
    if (m_page) {
        // Return render-item ownership to the page before QObject teardown.
        m_page->detachView();
        m_page->disconnect(this);
        m_page->deleteLater();
        m_page = nullptr;
    }
}

void BrowserTab::connectPage()
{
    connect(m_page, &IBrowserPage::titleChanged, this, [this](const QString &title) {
        if (m_title == title)
            return;
        m_title = title;
        emit titleChanged();
    });
    connect(m_page, &IBrowserPage::urlChanged, this, [this](const QUrl &url) {
        if (m_isNewTab && (url.isEmpty() || url == QUrl(QStringLiteral("about:blank"))))
            return;
        m_isNewTab = false;
        emit isNewTabChanged();
        m_crashed = false;
        emit crashedChanged();
        if (m_url == url)
            return;
        m_url = url;
        m_iconUrl.clear();
        emit iconUrlChanged();
        emit urlChanged();
    });
    connect(m_page, &IBrowserPage::iconChanged, this, [this](const QUrl &icon) {
        if (m_iconUrl == icon)
            return;
        m_iconUrl = icon;
        emit iconUrlChanged();
    });
    connect(m_page, &IBrowserPage::loadingChanged, this, [this](bool loading) {
        if (m_loading == loading)
            return;
        m_loading = loading;
        emit loadingChanged();
    });
    connect(m_page, &IBrowserPage::loadProgressChanged, this, [this](int progress) {
        if (m_loadProgress == progress)
            return;
        m_loadProgress = progress;
        emit loadProgressChanged();
    });
    connect(m_page, &IBrowserPage::canGoBackChanged, this, [this](bool can) {
        if (m_canGoBack == can)
            return;
        m_canGoBack = can;
        emit canGoBackChanged();
    });
    connect(m_page, &IBrowserPage::canGoForwardChanged, this, [this](bool can) {
        if (m_canGoForward == can)
            return;
        m_canGoForward = can;
        emit canGoForwardChanged();
    });
    connect(m_page, &IBrowserPage::zoomFactorChanged, this, [this](double factor) {
        if (qFuzzyCompare(m_zoomFactor, factor))
            return;
        m_zoomFactor = factor;
        emit zoomFactorChanged();
    });
    connect(m_page, &IBrowserPage::loadFinished, this,
            [this](bool ok, const QString &error) {
                const QString newError = ok ? QString() : error;
                if (m_errorString != newError) {
                    m_errorString = newError;
                    emit errorStringChanged();
                }
                emit loadFinished(ok, m_url, title());
            });
    connect(m_page, &IBrowserPage::renderProcessTerminated, this,
            [this](const QString &reason, int code) {
                setCrashed(QStringLiteral("The page process %1 (code %2)")
                               .arg(reason)
                               .arg(code));
            });
    connect(m_page, &IBrowserPage::audibleChanged, this,
            [this](bool audible, bool muted) {
                if (m_audible == audible && m_muted == muted)
                    return;
                m_audible = audible;
                m_muted = muted;
                emit audioChanged();
            });
}

QString BrowserTab::title() const
{
    if (!m_title.trimmed().isEmpty())
        return m_title.trimmed();
    if (m_isNewTab)
        return QStringLiteral("New Tab");
    return m_url.host().isEmpty() ? m_url.toString() : m_url.host();
}

QQuickItem *BrowserTab::view() const
{
    return m_page ? m_page->view() : nullptr;
}

QObject *BrowserTab::page() const
{
    return m_page;
}

void BrowserTab::navigate(const QUrl &url)
{
    if (!m_page || !url.isValid())
        return;
    if (url.scheme() == QStringLiteral("kestrel")) {
        resetToNewTab();
        return;
    }
    m_crashed = false;
    m_crashReason.clear();
    emit crashedChanged();
    m_isNewTab = false;
    emit isNewTabChanged();
    if (!m_errorString.isEmpty()) {
        m_errorString.clear();
        emit errorStringChanged();
    }
    emit navigationStarted();
    m_page->navigate(url);
}

void BrowserTab::goBack()
{
    if (m_page)
        m_page->goBack();
}

void BrowserTab::goForward()
{
    if (m_page)
        m_page->goForward();
}

void BrowserTab::reload()
{
    if (!m_page)
        return;
    m_crashed = false;
    m_crashReason.clear();
    emit crashedChanged();
    m_page->reload();}

void BrowserTab::stop()
{
    if (m_page)
        m_page->stop();
}

void BrowserTab::setZoomFactor(double factor)
{
    if (m_page)
        m_page->setZoomFactor(factor);
}

void BrowserTab::resetToNewTab()
{
    m_isNewTab = true;
    m_url.clear();
    m_iconUrl.clear();
    m_title.clear();
    m_crashed = false;
    m_crashReason.clear();
    emit isNewTabChanged();
    emit urlChanged();
    emit iconUrlChanged();
    emit titleChanged();
    emit crashedChanged();
    if (m_page)
        m_page->navigate(QUrl(QStringLiteral("about:blank")));
}

void BrowserTab::setBookmarked(bool bookmarked)
{
    if (m_isBookmarked == bookmarked)
        return;
    m_isBookmarked = bookmarked;
    emit isBookmarkedChanged();
}

void BrowserTab::setCrashed(const QString &reason)
{
    m_crashed = true;
    m_crashReason = reason;
    m_loading = false;
    emit crashedChanged();
    emit loadingChanged();
}

void BrowserTab::detachView()
{
    if (m_page)
        m_page->detachView();
}

} // namespace Kestrel
