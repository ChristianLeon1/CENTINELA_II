// AÑO: 2026 CREADOR: Ramírez León Christian Yael

#include "configmanager.h"
#include "paths.h"

#include <QFile>
#include <QJSEngine>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QtDebug>

namespace {
QVariantMap configPorDefecto()
{
    return {
        {QStringLiteral("puerto"), QString()},
        {QStringLiteral("baudrate"), 115200},
        {QStringLiteral("altitud_inicial"), 2240.0},
        {QStringLiteral("offset_pitch"), 0.0},
        {QStringLiteral("offset_roll"), 0.0},
        {QStringLiteral("offset_yaw"), 0.0},
        {QStringLiteral("tema"), QStringLiteral("oscuro")},
    };
}
} // namespace

ConfigManager::ConfigManager(QObject* parent)
    : QObject(parent)
{
    reload();
}

ConfigManager* ConfigManager::instance()
{
    static ConfigManager* s = new ConfigManager();
    return s;
}

ConfigManager* ConfigManager::create(QQmlEngine*, QJSEngine*)
{
    QJSEngine::setObjectOwnership(instance(), QJSEngine::CppOwnership);
    return instance();
}

void ConfigManager::reload()
{
    m_data = configPorDefecto();
    QFile f(Paths::configFile());
    if (!f.exists())
        return;
    if (!f.open(QIODevice::ReadOnly)) {
        qWarning() << "Error leyendo JSON:" << f.errorString();
        return;
    }
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "Error leyendo JSON:" << err.errorString();
        return;
    }
    // Se mezcla con los valores por defecto por si falta alguna clave
    const QVariantMap leido = doc.object().toVariantMap();
    for (auto it = leido.cbegin(); it != leido.cend(); ++it)
        m_data.insert(it.key(), it.value());
}

void ConfigManager::save() const
{
    QSaveFile f(Paths::configFile());
    if (!f.open(QIODevice::WriteOnly)) {
        qWarning() << "Error guardando JSON:" << f.errorString();
        return;
    }
    f.write(QJsonDocument(QJsonObject::fromVariantMap(m_data)).toJson(QJsonDocument::Indented));
    if (!f.commit())
        qWarning() << "Error guardando JSON:" << f.errorString();
}

QVariant ConfigManager::get(const QString& clave, const QVariant& defecto) const
{
    return m_data.value(clave, defecto);
}

void ConfigManager::update(const QVariantMap& valores)
{
    reload();  // el archivo es la fuente de verdad
    for (auto it = valores.cbegin(); it != valores.cend(); ++it)
        m_data.insert(it.key(), it.value());
    save();
}
