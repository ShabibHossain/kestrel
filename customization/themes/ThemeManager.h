#pragma once

#include <QHash>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

namespace Kestrel {

class SettingsService;

/**
 * Loads, validates and applies theme token sets.
 *
 * Themes are data. QML must read Theme.tokens rather than hardcoding visual
 * values, which is what makes live theme switching and user-created themes
 * real. Invalid themes are rejected with a reason and never partially applied.
 */
class ThemeManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString activeThemeId READ activeThemeId NOTIFY activeThemeChanged)
    Q_PROPERTY(QVariantMap tokens READ tokens NOTIFY tokensChanged)
    Q_PROPERTY(QVariantList availableThemes READ availableThemes NOTIFY availableThemesChanged)
    Q_PROPERTY(QStringList issues READ issues NOTIFY issuesChanged)

public:
    explicit ThemeManager(SettingsService *settings, QObject *parent = nullptr);

    bool initialize(const QString &bundledDir, const QString &userDir,
                    QString *errorMessage = nullptr);

    QString activeThemeId() const { return m_activeId; }
    QVariantMap tokens() const { return m_tokens; }
    QVariantList availableThemes() const;
    QStringList issues() const { return m_issues; }

    Q_INVOKABLE bool setTheme(const QString &id);
    Q_INVOKABLE bool setAccentColor(const QString &color);
    Q_INVOKABLE QVariantMap themeById(const QString &id) const;

signals:
    void activeThemeChanged();
    void tokensChanged();
    void availableThemesChanged();
    void issuesChanged();
    void errorOccurred(const QString &message);

private:
    struct Theme {
        QString id;
        QString name;
        QString variant;
        QString author;
        QString description;
        QVariantMap tokens;
        QString sourcePath;
    };

    void loadDirectory(const QString &directory, bool userThemes);
    bool loadFile(const QString &filePath, bool userThemes);
    bool validateTheme(const Theme &theme, QString *errorMessage) const;
    void applyTheme(const QString &id);
    QVariantMap buildTokens(const Theme &theme) const;
    void addIssue(const QString &issue);
    void connectSettings();

    SettingsService *m_settings = nullptr;
    QHash<QString, Theme> m_themes;
    QStringList m_order;
    QString m_activeId;
    QVariantMap m_tokens;
    QStringList m_issues;
    bool m_initialized = false;
};

} // namespace Kestrel
