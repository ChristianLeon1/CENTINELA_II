// AÑO: 2026 CREADOR: Christian Yael Ramírez León
//
// Conjunto de segmentos 3D (pares de puntos) para Qt Quick 3D: rejilla del
// piso y ejes de la gráfica de trayectoria.

#pragma once

#include <QVariantList>
#include <QtQuick3D/qquick3dgeometry.h>

class LineSetGeometry : public QQuick3DGeometry
{
    Q_OBJECT
    QML_ELEMENT

    // Lista de vector3d: cada par consecutivo es un segmento
    Q_PROPERTY(QVariantList points READ points WRITE setPoints NOTIFY pointsChanged)

public:
    explicit LineSetGeometry(QQuick3DObject* parent = nullptr);

    QVariantList points() const { return m_points; }
    void setPoints(const QVariantList& p);

Q_SIGNALS:
    void pointsChanged();

private:
    void reconstruir();
    QVariantList m_points;
};
