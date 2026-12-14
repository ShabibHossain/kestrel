#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

namespace Kestrel {

class Database;

/**
 * Typed, validated application settings.
 *
 * Defaults come from data/schemas/settings.schema.json. Persisted values are
 * stored as JSON in the profile database. Unknown keys, wrong types, and
 * out-of-range values are rejected rather than silently accepted.
 */
class SettingsService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap values READ values NOTIFY valuesChanged)
    Q_PROPERTY(QVariantList schemaKeys READ schemaKeys CONSTANT)

public:
    explicit SettingsService(QObject *parent = nullptr);
    ~SettingsService() override;

    bool initialize(Database *database, const QString &schemaPath,
                    QString *errorMessage = nullptr);

    QVariantMap values() const { return m_values; }
    QVariantList schemaKeys() const;

    QVariant value(const QString &key) const;
    Q_INVOKABLE QVariant setting(const QString &key) const;
    bool contains(const QString &key) const;
    bool validate(const QString &key, const QVariant &value,
                  QString *errorMessage = nullptr) const;

    bool setValue(const QString &key, const QVariant &value,
                  QString *errorMessage = nullptr);
    Q_INVOKABLE bool set(const QString &key, const QVariant &value);

    QVariantMap defaults() const { return m_defaults; }

signals:
    void valuesChanged();
    void changed(const QString &key, const QVariant &value);
    void errorOccurred(const QString &message);

private:
    bool loadSchema(const QString &schemaPath, QString *errorMessage);
    bool loadPersisted(QString *errorMessage);
    bool persist(const QString &key, const QVariant &value,
                 QString *errorMessage);

    Database *m_database = nullptr;
    QVariantMap m_defaults;
    QVariantMap m_properties; // raw schema property objects
    QVariantMap m_values;
};

} // namespace Kestrel
