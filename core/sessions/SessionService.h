#pragma once

#include <QString>
#include <QUrl>
#include <QVector>

namespace Kestrel {

class Database;

struct SessionTab {
    QUrl url;
    QString title;
    bool active = false;
};

/**
 * Persists the current window's tab set.
 *
 * Only navigable URLs are stored. The internal new-tab surface is represented
 * by the absence of a URL so restoring a session does not write engine URLs
 * that do not exist.
 */
class SessionService
{
public:
    explicit SessionService(Database *database);

    bool save(const QVector<SessionTab> &tabs, QString *errorMessage = nullptr);
    QVector<SessionTab> restore(bool *found = nullptr) const;
    bool clear(QString *errorMessage = nullptr) const;

private:
    Database *m_database;
};

} // namespace Kestrel
