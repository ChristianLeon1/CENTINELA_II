// AÑO: 2026 CREADOR: Christian Yael Ramírez León

#include "trajectorygeometry.h"

#include <QByteArray>

#include <algorithm>
#include <cmath>

namespace {
constexpr double kRadioTierra = 6378137.0;
constexpr float kMovMinM = 0.3f;   // sin movimiento apreciable por debajo de esto

inline QVector3D aMundo(const QVector3D& enu) { return {enu.x(), enu.z(), -enu.y()}; }
} // namespace

TrajectoryGeometry::TrajectoryGeometry(QQuick3DObject* parent)
    : QQuick3DGeometry(parent)
{
    reconstruir();
}

void TrajectoryGeometry::setTrack(TrackStore* t)
{
    if (m_track == t)
        return;
    if (m_track)
        disconnect(m_track, nullptr, this, nullptr);
    m_track = t;
    limpiar();
    if (m_track) {
        connect(m_track, &TrackStore::appended, this, &TrajectoryGeometry::onAppended);
        connect(m_track, &TrackStore::cleared, this, &TrajectoryGeometry::limpiar);
        if (!m_track->points().empty())
            onAppended(0);
    }
    Q_EMIT trackChanged();
}

QVector3D TrajectoryGeometry::firstPoint() const
{
    return m_enu.empty() ? QVector3D() : aMundo(m_enu.front());
}

QVector3D TrajectoryGeometry::lastPoint() const
{
    return m_enu.empty() ? QVector3D() : aMundo(m_enu.back());
}

QVector3D TrajectoryGeometry::lastENU() const
{
    return m_enu.empty() ? QVector3D() : m_enu.back();
}

void TrajectoryGeometry::limpiar()
{
    m_enu.clear();
    m_tieneOrigen = false;
    reconstruir();
}

void TrajectoryGeometry::onAppended(qsizetype primero)
{
    if (!m_track)
        return;
    const auto& pts = m_track->points();
    bool cambio = false;
    for (std::size_t i = std::size_t(primero); i < pts.size(); ++i) {
        const GeoFix& p = pts[i];
        if (!m_tieneOrigen) {
            m_lat0 = p.lat;
            m_lon0 = p.lon;
            m_cosLat0 = std::cos(p.lat * M_PI / 180.0);
            m_tieneOrigen = true;
        }
        const float e = float((p.lon - m_lon0) * M_PI / 180.0 * kRadioTierra * m_cosLat0);
        const float n = float((p.lat - m_lat0) * M_PI / 180.0 * kRadioTierra);
        const float a = float(p.alt);
        if (!m_enu.empty()) {
            const QVector3D& u = m_enu.back();
            if (std::abs(e - u.x()) < kMovMinM && std::abs(n - u.y()) < kMovMinM
                && std::abs(a - u.z()) < kMovMinM)
                continue;
        }
        if (m_enu.size() == kMaxPuntos)
            m_enu.erase(m_enu.begin(), m_enu.begin() + std::ptrdiff_t(kMaxPuntos / 2));
        m_enu.emplace_back(e, n, a);
        cambio = true;
    }
    if (cambio)
        reconstruir();
}

void TrajectoryGeometry::reconstruir()
{
    QVector3D mn(0, 0, 0), mx(0, 0, 0);
    if (!m_enu.empty()) {
        mn = mx = m_enu.front();
        for (const QVector3D& p : m_enu) {
            mn = QVector3D(std::min(mn.x(), p.x()), std::min(mn.y(), p.y()), std::min(mn.z(), p.z()));
            mx = QVector3D(std::max(mx.x(), p.x()), std::max(mx.y(), p.y()), std::max(mx.z(), p.z()));
        }
    }
    // Caja cúbica, mínimo 10 m por lado; el piso queda en la altitud mínima
    const QVector3D d = mx - mn;
    m_radius = std::max(5.0f, std::max({d.x(), d.y(), d.z()}) * 0.5f * 1.1f);
    m_minAlt = mn.z();
    m_center = QVector3D((mn.x() + mx.x()) * 0.5f, mn.z() + m_radius, -(mn.y() + mx.y()) * 0.5f);

    QByteArray datos;
    datos.resize(qsizetype(m_enu.size() * 3 * sizeof(float)));
    auto* f = reinterpret_cast<float*>(datos.data());
    for (const QVector3D& p : m_enu) {
        const QVector3D w = aMundo(p);
        *f++ = w.x();
        *f++ = w.y();
        *f++ = w.z();
    }

    clear();
    setPrimitiveType(QQuick3DGeometry::PrimitiveType::LineStrip);
    setStride(3 * sizeof(float));
    addAttribute(QQuick3DGeometry::Attribute::PositionSemantic, 0,
                 QQuick3DGeometry::Attribute::F32Type);
    setVertexData(datos);
    setBounds(aMundo(QVector3D(mn.x(), mx.y(), mn.z())), aMundo(QVector3D(mx.x(), mn.y(), mx.z())));
    update();
    Q_EMIT boundsChanged();
}
