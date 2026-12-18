// AÑO: 2026 CREADOR: Christian Yael Ramírez León

#include "maptrail.h"

#include "polyline.h"

#include <QSGFlatColorMaterial>
#include <QSGGeometryNode>

#include <algorithm>
#include <cmath>

namespace {
constexpr double kRadioTierra = 6378137.0;
constexpr double kDistMinM = 0.3;  // un punto cada ~30 cm (como en Leaflet)

double distanciaM(const GeoFix& a, const GeoFix& b)
{
    const double lat = (a.lat + b.lat) * 0.5 * M_PI / 180.0;
    const double dx = (b.lon - a.lon) * M_PI / 180.0 * std::cos(lat);
    const double dy = (b.lat - a.lat) * M_PI / 180.0;
    return std::hypot(dx, dy) * kRadioTierra;
}
} // namespace

MapTrail::MapTrail(QQuickItem* parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
}

double MapTrail::lonToX(double lon, int zoom)
{
    return (lon + 180.0) / 360.0 * 256.0 * std::ldexp(1.0, zoom);
}

double MapTrail::latToY(double lat, int zoom)
{
    const double s = std::sin(std::clamp(lat, -85.05112878, 85.05112878) * M_PI / 180.0);
    return (0.5 - std::log((1 + s) / (1 - s)) / (4 * M_PI)) * 256.0 * std::ldexp(1.0, zoom);
}

void MapTrail::setTrack(TrackStore* t)
{
    if (m_track == t)
        return;
    if (m_track)
        disconnect(m_track, nullptr, this, nullptr);
    m_track = t;
    limpiar();
    if (m_track) {
        connect(m_track, &TrackStore::appended, this, &MapTrail::onAppended);
        connect(m_track, &TrackStore::cleared, this, &MapTrail::limpiar);
        if (!m_track->points().empty())
            onAppended(0);
    }
    Q_EMIT trackChanged();
}

void MapTrail::setOriginX(double v)
{
    if (v == m_originX)
        return;
    m_originX = v;
    Q_EMIT originChanged();
    marcar();
}

void MapTrail::setOriginY(double v)
{
    if (v == m_originY)
        return;
    m_originY = v;
    Q_EMIT originChanged();
    marcar();
}

void MapTrail::setZoom(int z)
{
    if (z == m_zoom)
        return;
    m_zoom = z;
    reproyectar();
    Q_EMIT zoomChanged();
}

void MapTrail::setColor(const QColor& c)
{
    if (c == m_color)
        return;
    m_color = c;
    m_colorDirty = true;
    Q_EMIT colorChanged();
    update();
}

void MapTrail::setLineWidth(qreal w)
{
    if (qFuzzyCompare(w, m_lineWidth))
        return;
    m_lineWidth = w;
    Q_EMIT lineWidthChanged();
    marcar();
}

void MapTrail::limpiar()
{
    m_geo.clear();
    m_world.clear();
    Q_EMIT pointCountChanged();
    marcar();
}

void MapTrail::reproyectar()
{
    m_world.clear();
    m_world.reserve(m_geo.size());
    for (const GeoFix& g : m_geo)
        m_world.emplace_back(lonToX(g.lon, m_zoom), latToY(g.lat, m_zoom));
    marcar();
}

void MapTrail::onAppended(qsizetype primero)
{
    if (!m_track)
        return;
    const auto& pts = m_track->points();
    bool cambio = false;
    for (std::size_t i = std::size_t(primero); i < pts.size(); ++i) {
        const GeoFix& p = pts[i];
        if (!m_geo.empty() && distanciaM(m_geo.back(), p) <= kDistMinM)
            continue;
        m_geo.push_back(p);
        m_world.emplace_back(lonToX(p.lon, m_zoom), latToY(p.lat, m_zoom));
        cambio = true;
    }
    if (m_geo.size() > kMaxTraza) {
        const auto sobra = std::ptrdiff_t(m_geo.size() - kMaxTraza);
        m_geo.erase(m_geo.begin(), m_geo.begin() + sobra);
        m_world.erase(m_world.begin(), m_world.begin() + sobra);
    }
    if (cambio) {
        Q_EMIT pointCountChanged();
        marcar();
    }
}

void MapTrail::marcar()
{
    m_dirty = true;
    polish();
}

void MapTrail::updatePolish()
{
    if (!m_dirty)
        return;
    m_dirty = false;
    std::vector<QPointF> local;
    local.reserve(m_world.size());
    for (const QPointF& p : m_world)
        local.emplace_back(p.x() - m_originX, p.y() - m_originY);
    Poly::dedupe(local);
    Poly::strokeStrip(local, float(m_lineWidth), m_verts);
    update();
}

QSGNode* MapTrail::updatePaintNode(QSGNode* old, UpdatePaintNodeData*)
{
    auto* nodo = static_cast<QSGGeometryNode*>(old);
    if (!nodo) {
        nodo = new QSGGeometryNode;
        auto* g = new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 0);
        g->setDrawingMode(QSGGeometry::DrawTriangleStrip);
        g->setVertexDataPattern(QSGGeometry::StreamPattern);
        nodo->setGeometry(g);
        nodo->setMaterial(new QSGFlatColorMaterial);
        nodo->setFlags(QSGNode::OwnsGeometry | QSGNode::OwnsMaterial);
        m_colorDirty = true;
    }
    if (m_colorDirty) {
        static_cast<QSGFlatColorMaterial*>(nodo->material())->setColor(m_color);
        nodo->markDirty(QSGNode::DirtyMaterial);
        m_colorDirty = false;
    }
    Poly::upload(nodo->geometry(), m_verts);
    nodo->markDirty(QSGNode::DirtyGeometry);
    return nodo;
}
