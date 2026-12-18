// AÑO: 2026 CREADOR: Christian Yael Ramírez León
//
// Posiciones GPS con fix válido (lat, lon, altitud relativa), hilo GUI.
// El mapa y la trayectoria 3D se suscriben y conservan cada uno su propia
// copia filtrada, para poder limpiarse de forma independiente.

#pragma once

#include "telemetryhub.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <vector>

class TrackStore : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Lo crea Backend")

public:
    explicit TrackStore(QObject* parent = nullptr) : QObject(parent) {}

    const std::vector<GeoFix>& points() const { return m_points; }
    void append(const std::vector<GeoFix>& nuevos);
    Q_INVOKABLE void clear();

Q_SIGNALS:
    void appended(qsizetype primero);  // índice del primer punto nuevo
    void cleared();

private:
    static constexpr std::size_t kMax = 1'000'000;
    std::vector<GeoFix> m_points;
};
