// AÑO: 2026 CREADOR: Christian Yael Ramírez León
//
// Geometría Qt Quick 3D de la trayectoria (Este, Norte, Altitud).
//
// Sustituye la proyección en perspectiva hecha a mano con numpy + QPainter:
// los vértices van a un buffer de la GPU y la cámara, la perspectiva y la
// rotación las resuelve el pipeline 3D.
//
// Ejes de Qt Quick 3D: X = Este, Y = Altitud (arriba), Z = -Norte.
// El origen es la primera posición con fix GPS válido.

#pragma once

#include "trackstore.h"

#include <QPointer>
#include <QVector3D>
#include <QtQuick3D/qquick3dgeometry.h>

#include <vector>

class TrajectoryGeometry : public QQuick3DGeometry
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(TrackStore* track READ track WRITE setTrack NOTIFY trackChanged)
    // Caja cúbica que contiene la trayectoria (misma escala en los 3 ejes)
    Q_PROPERTY(QVector3D center READ center NOTIFY boundsChanged)
    Q_PROPERTY(float radius READ radius NOTIFY boundsChanged)
    Q_PROPERTY(float minAlt READ minAlt NOTIFY boundsChanged)
    Q_PROPERTY(int pointCount READ pointCount NOTIFY boundsChanged)
    Q_PROPERTY(QVector3D firstPoint READ firstPoint NOTIFY boundsChanged)
    Q_PROPERTY(QVector3D lastPoint READ lastPoint NOTIFY boundsChanged)
    // Última posición en (Este, Norte, Altitud) para el texto informativo
    Q_PROPERTY(QVector3D lastENU READ lastENU NOTIFY boundsChanged)

public:
    explicit TrajectoryGeometry(QQuick3DObject* parent = nullptr);

    TrackStore* track() const { return m_track; }
    void setTrack(TrackStore* t);

    QVector3D center() const { return m_center; }
    float radius() const { return m_radius; }
    float minAlt() const { return m_minAlt; }
    int pointCount() const { return int(m_enu.size()); }
    QVector3D firstPoint() const;
    QVector3D lastPoint() const;
    QVector3D lastENU() const;

    Q_INVOKABLE void limpiar();

Q_SIGNALS:
    void trackChanged();
    void boundsChanged();

private:
    void onAppended(qsizetype primero);
    void reconstruir();

    static constexpr std::size_t kMaxPuntos = 20000;

    QPointer<TrackStore> m_track;
    bool m_tieneOrigen = false;
    double m_lat0 = 0, m_lon0 = 0, m_cosLat0 = 1;
    std::vector<QVector3D> m_enu;   // (E, N, Alt) en metros

    QVector3D m_center{0, 5, 0};
    float m_radius = 5.0f;
    float m_minAlt = 0.0f;
};
