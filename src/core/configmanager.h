// AÑO: 2026 CREADOR: Ramírez León Christian Yael
//
// Lectura/escritura del JSON de configuración (mismo archivo y claves que la
// versión Python). Vive en el hilo GUI; el worker recibe sus parámetros por
// señales, nunca lee la configuración directamente.

#pragma once

#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class ConfigManager : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Config)
    QML_SINGLETON

public:
    static ConfigManager* instance();
    static ConfigManager* create(QQmlEngine*, QJSEngine*);

    Q_INVOKABLE QVariant get(const QString& clave, const QVariant& defecto = QVariant()) const;
    // Mezcla solo las claves indicadas con el archivo actual y guarda.
    Q_INVOKABLE void update(const QVariantMap& valores);

    QVariantMap data() const { return m_data; }
    void reload();

private:
    explicit ConfigManager(QObject* parent = nullptr);
    void save() const;

    QVariantMap m_data;
};
