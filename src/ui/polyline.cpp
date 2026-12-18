// AÑO: 2026 CREADOR: Christian Yael Ramírez León

#include "polyline.h"

#include <cmath>

namespace Poly {

namespace {
inline QPointF normalizar(QPointF v)
{
    const double l = std::hypot(v.x(), v.y());
    return l > 1e-12 ? v / l : QPointF(0, 0);
}
inline QPointF perp(QPointF v) { return {-v.y(), v.x()}; }
inline double dot(QPointF a, QPointF b) { return a.x() * b.x() + a.y() * b.y(); }
} // namespace

void dedupe(std::vector<QPointF>& pts, double eps)
{
    if (pts.size() < 2)
        return;
    std::size_t w = 1;
    for (std::size_t r = 1; r < pts.size(); ++r) {
        const QPointF d = pts[r] - pts[w - 1];
        if (std::abs(d.x()) > eps || std::abs(d.y()) > eps)
            pts[w++] = pts[r];
    }
    pts.resize(w);
}

void strokeStrip(const std::vector<QPointF>& pts, float ancho, std::vector<QSGGeometry::Point2D>& out)
{
    out.clear();
    const std::size_t n = pts.size();
    if (n < 2)
        return;
    out.reserve(n * 2);
    const double hw = ancho * 0.5;

    for (std::size_t i = 0; i < n; ++i) {
        QPointF normal;
        double largo = hw;
        if (i == 0) {
            normal = perp(normalizar(pts[1] - pts[0]));
        } else if (i == n - 1) {
            normal = perp(normalizar(pts[i] - pts[i - 1]));
        } else {
            const QPointF dPrev = normalizar(pts[i] - pts[i - 1]);
            const QPointF dNext = normalizar(pts[i + 1] - pts[i]);
            const QPointF tang = normalizar(dPrev + dNext);
            if (tang.isNull()) {  // giro de 180°
                normal = perp(dPrev);
            } else {
                normal = perp(tang);
                const double c = dot(normal, perp(dPrev));
                // Límite de inglete: evita picos larguísimos en giros cerrados
                largo = hw / std::max(c, 0.25);
            }
        }
        const QPointF a = pts[i] + normal * largo;
        const QPointF b = pts[i] - normal * largo;
        out.push_back({float(a.x()), float(a.y())});
        out.push_back({float(b.x()), float(b.y())});
    }
}

} // namespace Poly
