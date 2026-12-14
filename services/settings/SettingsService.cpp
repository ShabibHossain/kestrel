#include "services/settings/SettingsService.h"

#include "core/storage/Database.h"

#include <QColor>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>

namespace Kestrel {

namespace {
void setError(QString *out, const QString &message)
{
    if (out)
        *out = message;
}

bool valueMatchesType(const QVariant &value, const QString &type)
{
    if (type == QStringLiteral("string"))
        return value.metaType().id() == QMetaType::QString;
    if (type == QStringLiteral("boolean"))
        return value.metaType().id() == QMetaType::Bool;
    if (type == QStringLiteral("number")) {
        const int id = value.metaType().id();
        return id == QMetaType::Int || id == QMetaType::LongLong
            || id == QMetaType::Double || id == QMetaType::UInt
            || id == QMetaType::ULongLong;
    }
    if (type == QStringLiteral("object"))
        return value.metaType().id() == QMetaType::QVariantMap;
    if (type == QStringLiteral("array"))
        return value.metaType().id() == QMetaType::QVariantList;
    return true;
}
} // namespace

SettingsService::SettingsService(QObject *parent)
    : QObject(parent)
{
}

SettingsService::~SettingsService() = default;

bool SettingsService::initialize(Database *database, const QString &schemaPath,
                                 QString *errorMessage)
{
    m_database = database;
    if (!m_database || !m_database->isOpen()) {
        setError(errorMessage, QStringLiteral("Settings require an open database"));
        return false;
    }
    if (!loadSchema(schemaPath, errorMessage))
        return false;
    if (!loadPersisted(errorMessage))
        return false;
    emit valuesChanged();
    return true;
}

bool SettingsService::loadSchema(const QString &schemaPath, QString *errorMessage)
{
    QFile file(schemaPath);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(errorMessage, QStringLiteral("Cannot read settings schema %1: %2")
                                   .arg(schemaPath, file.errorString()));
        return false;
    }
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        setError(errorMessage, QStringLiteral("Invalid settings schema %1: %2")
                                   .arg(schemaPath, parseError.errorString()));
        return false;
    }

    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("schemaVersion")).toInt() != 1) {
        setError(errorMessage, QStringLiteral("Unsupported settings schema version"));
        return false;
    }
    const QJsonObject properties = root.value(QStringLiteral("properties")).toObject();
    if (properties.isEmpty()) {
        setError(errorMessage, QStringLiteral("Settings schema has no properties"));
        return false;
    }

    m_defaults.clear();
    m_properties.clear();
    m_values.clear();

    for (auto it = properties.begin(); it != properties.end(); ++it) {
        if (!it.value().isObject()) {
            setError(errorMessage, QStringLiteral("Settings schema entry '%1' is not an object")
                                       .arg(it.key()));
            return false;
        }
        const QJsonObject property = it.value().toObject();
        const QString type = property.value(QStringLiteral("type")).toString();
        if (type.isEmpty()) {
            setError(errorMessage, QStringLiteral("Settings schema entry '%1' has no type")
                                       .arg(it.key()));
            return false;
        }
        if (!property.contains(QStringLiteral("default"))) {
            setError(errorMessage, QStringLiteral("Settings schema entry '%1' has no default")
                                       .arg(it.key()));
            return false;
        }
        const QVariant defaultValue = property.value(QStringLiteral("default")).toVariant();
        if (!valueMatchesType(defaultValue, type)) {
            setError(errorMessage, QStringLiteral("Default for '%1' does not match type '%2'")
                                       .arg(it.key(), type));
            return false;
        }
        m_defaults.insert(it.key(), defaultValue);
        m_properties.insert(it.key(), property.toVariantMap());
    }

    m_values = m_defaults;

    // Validate defaults against enums/ranges as well.
    for (auto it = m_defaults.begin(); it != m_defaults.end(); ++it) {
        QString validationError;
        if (!validate(it.key(), it.value(), &validationError)) {
            setError(errorMessage, QStringLiteral("Invalid default for '%1': %2")
                                       .arg(it.key(), validationError));
            return false;
        }
    }
    return true;
}

bool SettingsService::loadPersisted(QString *errorMessage)
{
    QSqlQuery query(m_database->handle());
    if (!query.exec(QStringLiteral("SELECT key, value FROM settings"))) {
        setError(errorMessage, QStringLiteral("Cannot read settings: %1")
                                   .arg(query.lastError().text()));
        return false;
    }

    while (query.next()) {
        const QString key = query.value(0).toString();
        if (!m_properties.contains(key))
            continue; // ignore values from newer/older schemas
        const QByteArray raw = query.value(1).toByteArray();
        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
        if (parseError.error != QJsonParseError::NoError) {
            emit errorOccurred(QStringLiteral("Ignoring invalid setting '%1'").arg(key));
            continue;
        }
        const QVariant value = doc.isObject()
            ? doc.object().value(QStringLiteral("value")).toVariant()
            : doc.toVariant();
        QString validationError;
        if (!validate(key, value, &validationError)) {
            emit errorOccurred(QStringLiteral("Ignoring setting '%1': %2")
                                   .arg(key, validationError));
            continue;
        }
        m_values.insert(key, value);
    }
    return true;
}

QVariant SettingsService::value(const QString &key) const
{
    return m_values.value(key);
}

QVariant SettingsService::setting(const QString &key) const
{
    return value(key);
}

bool SettingsService::contains(const QString &key) const
{
    return m_properties.contains(key);
}

QVariantList SettingsService::schemaKeys() const
{
    QVariantList keys;
    const QStringList names = m_properties.keys();
    keys.reserve(names.size());
    for (const QString &name : names)
        keys.append(name);
    return keys;
}

bool SettingsService::validate(const QString &key, const QVariant &value,
                               QString *errorMessage) const
{
    if (!m_properties.contains(key)) {
        setError(errorMessage, QStringLiteral("Unknown setting '%1'").arg(key));
        return false;
    }
    const QVariantMap property = m_properties.value(key).toMap();
    const QString type = property.value(QStringLiteral("type")).toString();
    if (!valueMatchesType(value, type)) {
        setError(errorMessage, QStringLiteral("Setting '%1' must be of type %2")
                                   .arg(key, type));
        return false;
    }

    if (type == QStringLiteral("string")) {
        const QString stringValue = value.toString();
        const QVariantList allowed = property.value(QStringLiteral("enum")).toList();
        if (!allowed.isEmpty()) {
            bool matched = false;
            for (const QVariant &candidate : allowed) {
                if (candidate.toString() == stringValue) {
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                setError(errorMessage, QStringLiteral("Setting '%1' must be one of the allowed values")
                                           .arg(key));
                return false;
            }
        }
        const int minLength = property.value(QStringLiteral("minLength"), 0).toInt();
        if (stringValue.size() < minLength) {
            setError(errorMessage, QStringLiteral("Setting '%1' is too short").arg(key));
            return false;
        }
        if (property.contains(QStringLiteral("pattern"))) {
            const QString pattern = property.value(QStringLiteral("pattern")).toString();
            // Patterns are used for simple safety checks (for example hex
            // colors). Invalid patterns fail closed.
            const QRegularExpression re(pattern);
            if (!re.isValid() || !re.match(stringValue).hasMatch()) {
                setError(errorMessage, QStringLiteral("Setting '%1' does not match its pattern")
                                           .arg(key));
                return false;
            }
        }
    }

    if (type == QStringLiteral("number")) {
        const double number = value.toDouble();
        if (property.contains(QStringLiteral("minimum"))
            && number < property.value(QStringLiteral("minimum")).toDouble()) {
            setError(errorMessage, QStringLiteral("Setting '%1' is below its minimum")
                                       .arg(key));
            return false;
        }
        if (property.contains(QStringLiteral("maximum"))
            && number > property.value(QStringLiteral("maximum")).toDouble()) {
            setError(errorMessage, QStringLiteral("Setting '%1' is above its maximum")
                                       .arg(key));
            return false;
        }
    }

    return true;
}

bool SettingsService::setValue(const QString &key, const QVariant &value,
                               QString *errorMessage)
{
    QString validationError;
    if (!validate(key, value, &validationError)) {
        setError(errorMessage, validationError);
        emit errorOccurred(validationError);
        return false;
    }
    if (m_values.value(key) == value)
        return true;
    if (!persist(key, value, errorMessage))
        return false;

    m_values.insert(key, value);
    emit valuesChanged();
    emit changed(key, value);
    return true;
}

bool SettingsService::set(const QString &key, const QVariant &value)
{
    return setValue(key, value);
}

bool SettingsService::persist(const QString &key, const QVariant &value,
                              QString *errorMessage)
{
    QSqlQuery query(m_database->handle());
    query.prepare(QStringLiteral(
        "INSERT INTO settings(key, value) VALUES(:key, :value) "
        "ON CONFLICT(key) DO UPDATE SET value = excluded.value"));
    query.bindValue(QStringLiteral(":key"), key);
    // A scalar JSON value cannot be a QJsonDocument on its own, so settings are
    // stored in a one-member object. This keeps strings, numbers and booleans
    // round-trippable instead of persisting SQL NULL.
    const QJsonDocument stored(
        QJsonObject{{QStringLiteral("value"), QJsonValue::fromVariant(value)}});
    query.bindValue(QStringLiteral(":value"),
                    QString::fromUtf8(stored.toJson(QJsonDocument::Compact)));
    if (!query.exec()) {
        setError(errorMessage, QStringLiteral("Cannot persist setting '%1': %2")
                                   .arg(key, query.lastError().text()));
        return false;
    }
    return true;
}

} // namespace Kestrel
