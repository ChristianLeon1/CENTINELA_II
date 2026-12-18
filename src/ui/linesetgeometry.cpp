// AÑO: 2026 CREADOR: Christian Yael Ramírez León

#include "linesetgeometry.h"

#include <QVector3D>

#include <algorithm>
#include <limits>

LineSetGeometry::LineSetGeometry(QQuick3DObject* parent)
    : QQuick3DGeometry(parent)
{
    reconstruir();
}

void LineSetGeometry::setPoints(const QVariantList& p)
{
    m_points = p;
    reconstruir();
    Q_EMIT pointsChanged();
}

void LineSetGeometry::reconstruir()
{
    const qsizetype n = m_points.size() & ~qsizetype(1);  // pares completos
    QByteArray datos;
    datos.resize(n * qsizetype(3 * sizeof(float)));
    auto* f = reinterpret_cast<float*>(datos.data());

    constexpr float inf = std::numeric_limits<float>::max();
    QVector3D mn(inf, inf, inf), mx(-inf, -inf, -inf);
    for (qsizetype i = 0; i < n; ++i) {
        const QVector3D v = m_points[i].value<QVector3D>();
        *f++ = v.x();
        *f++ = v.y();
        *f++ = v.z();
        mn = QVector3D(std::min(mn.x(), v.x()), std::min(mn.y(), v.y()), std::min(mn.z(), v.z()));
        mx = QVector3D(std::max(mx.x(), v.x()), std::max(mx.y(), v.y()), std::max(mx.z(), v.z()));
    }
    if (n == 0)
        mn = mx = QVector3D();

    clear();
    setPrimitiveType(QQuick3DGeometry::PrimitiveType::Lines);
    setStride(3 * sizeof(float));
    addAttribute(QQuick3DGeometry::Attribute::PositionSemantic, 0,
                 QQuick3DGeometry::Attribute::F32Type);
    setVertexData(datos);
    setBounds(mn, mx);
    update();
}
