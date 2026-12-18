// AÑO: 2026 CREADOR: Christian Yael Ramírez León

#include "telemetryplot.h"

#include "polyline.h"
#include "seriesstore.h"

#include <QSGFlatColorMaterial>
#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

constexpr double kPadding = 0.08;   // margen vertical (como pyqtgraph)
constexpr float kAlphaRelleno = 110.0f / 255.0f;

struct Marcas
{
    std::vector<double> valores;
    int decimales = 0;
};

// Divisiones "bonitas" (1, 2, 5 × 10^n) dentro de [lo, hi]
Marcas marcasBonitas(double lo, double hi, int maxMarcas)
{
    Marcas m;
    const double span = hi - lo;
    if (!(span > 0) || maxMarcas < 1)
        return m;
    const double crudo = span / maxMarcas;
    const double mag = std::pow(10.0, std::floor(std::log10(crudo)));
    const double norm = crudo / mag;
    const double paso = (norm <= 1 ? 1 : norm <= 2 ? 2 : norm <= 5 ? 5 : 10) * mag;
    m.decimales = std::max(0, int(-std::floor(std::log10(paso) + 1e-9)));
    for (double v = std::ceil(lo / paso) * paso; v <= hi + paso * 1e-6; v += paso)
        m.valores.push_back(std::abs(v) < paso * 1e-9 ? 0.0 : v);
    return m;
}

QSGGeometryNode* nuevoNodo(const QSGGeometry::AttributeSet& attrs, unsigned int modo, QSGMaterial* mat)
{
    auto* nodo = new QSGGeometryNode;
    auto* g = new QSGGeometry(attrs, 0);
    g->setDrawingMode(modo);
    g->setVertexDataPattern(QSGGeometry::StreamPattern);
    nodo->setGeometry(g);
    nodo->setMaterial(mat);
    nodo->setFlags(QSGNode::OwnsGeometry | QSGNode::OwnsMaterial);
    return nodo;
}

} // namespace

TelemetryPlot::TelemetryPlot(QQuickItem* parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
    setClip(true);
}

// ------------------------------------------------------------------
// Propiedades
// ------------------------------------------------------------------
void TelemetryPlot::setStore(SeriesStore* s)
{
    if (m_store == s)
        return;
    if (m_store)
        disconnect(m_store, nullptr, this, nullptr);
    m_store = s;
    if (m_store)
        connect(m_store, &SeriesStore::changed, this, &TelemetryPlot::onStoreChanged);
    Q_EMIT storeChanged();
    requestRebuild();
}

void TelemetryPlot::setSerie(int s)
{
    if (m_serie == s)
        return;
    m_serie = std::clamp(s, 0, int(SeriesStore::NumSeries) - 1);
    Q_EMIT serieChanged();
    requestRebuild();
}

void TelemetryPlot::setWindowSeconds(double w)
{
    if (qFuzzyCompare(m_window, w))
        return;
    m_window = w;
    Q_EMIT windowSecondsChanged();
    requestRebuild();
}

void TelemetryPlot::setLineColor(const QColor& c)
{
    if (m_lineColor == c)
        return;
    m_lineColor = c;
    m_colorsDirty = true;
    Q_EMIT lineColorChanged();
    requestRebuild();  // el relleno lleva el color en los vértices
}

void TelemetryPlot::setGridColor(const QColor& c)
{
    if (m_gridColor == c)
        return;
    m_gridColor = c;
    m_colorsDirty = true;
    Q_EMIT gridColorChanged();
    update();
}

void TelemetryPlot::setLineWidth(qreal w)
{
    if (qFuzzyCompare(m_lineWidth, w))
        return;
    m_lineWidth = w;
    Q_EMIT lineWidthChanged();
    requestRebuild();
}

void TelemetryPlot::setExtraSeries(const QList<int>& lista)
{
    QList<int> s;
    for (int v : lista)
        s << std::clamp(v, 0, int(SeriesStore::NumSeries) - 1);
    if (s == m_extraSeries)
        return;
    m_extraSeries = s;
    m_colorsDirty = true;
    Q_EMIT extraSeriesChanged();
    requestRebuild();
}

void TelemetryPlot::setExtraColors(const QList<QColor>& c)
{
    if (c == m_extraColors)
        return;
    m_extraColors = c;
    m_colorsDirty = true;
    Q_EMIT extraColorsChanged();
    update();
}

// ------------------------------------------------------------------
// Invalidación
// ------------------------------------------------------------------
void TelemetryPlot::onStoreChanged(quint32 mascara)
{
    quint32 propias = 1u << m_serie;
    for (int e : m_extraSeries)
        propias |= 1u << e;
    if (mascara & propias)
        requestRebuild();
}

void TelemetryPlot::requestRebuild()
{
    m_dirty = true;
    // Pestaña oculta: no se calcula nada; se rehace al volverse visible
    if (isVisible())
        polish();
}

void TelemetryPlot::geometryChange(const QRectF& nueva, const QRectF& vieja)
{
    QQuickItem::geometryChange(nueva, vieja);
    if (nueva.size() != vieja.size())
        requestRebuild();
}

void TelemetryPlot::itemChange(ItemChange cambio, const ItemChangeData& valor)
{
    QQuickItem::itemChange(cambio, valor);
    if (cambio == ItemVisibleHasChanged && valor.boolValue && m_dirty)
        polish();
}

void TelemetryPlot::setTicks(QList<qreal> xp, QStringList xl, QList<qreal> yp, QStringList yl)
{
    if (xp == m_xTickPos && xl == m_xTickLabels && yp == m_yTickPos && yl == m_yTickLabels)
        return;
    m_xTickPos = std::move(xp);
    m_xTickLabels = std::move(xl);
    m_yTickPos = std::move(yp);
    m_yTickLabels = std::move(yl);
    Q_EMIT ticksChanged();
}

// ------------------------------------------------------------------
// Cálculo de vértices (hilo GUI)
// ------------------------------------------------------------------
void TelemetryPlot::updatePolish()
{
    if (!m_dirty)
        return;
    m_dirty = false;

    m_pts.clear();
    m_lineVerts.clear();
    m_fillVerts.clear();
    m_gridVerts.clear();
    m_extraVerts.assign(std::size_t(m_extraSeries.size()), {});
    QList<qreal> extraLast;

    const double w = width();
    const double h = height();
    const bool habia = m_hasData;
    m_hasData = false;

    auto terminar = [&] {
        if (!m_hasData)
            setTicks({}, {}, {}, {});
        if (m_hasData || habia)
            Q_EMIT dataUpdated();
        update();
    };

    if (!m_store || w < 2 || h < 2) {
        terminar();
        return;
    }
    const SeriesStore::Buffer& buf = m_store->buffer(m_serie);
    const qsizetype n = buf.size();
    if (n == 0) {
        terminar();
        return;
    }

    const double* xs = buf.x.data();
    const double* ys = buf.y.data();

    // --- Ventana deslizante continua de `m_window` segundos ---
    const double tFin = xs[n - 1];
    const double tIni = tFin - m_window;
    qsizetype i0 = std::lower_bound(xs, xs + n, tIni) - xs;
    i0 = std::max<qsizetype>(0, i0 - 1);  // un punto antes para tocar el borde
    double x0 = std::max(tIni, xs[i0]);
    const double x1 = tFin;
    if (x1 - x0 < 1e-9)
        x0 = x1 - 1.0;

    // --- Rango vertical automático (solo lo visible) ---
    double yMin = std::numeric_limits<double>::infinity();
    double yMax = -yMin;
    for (qsizetype i = i0; i < n; ++i) {
        if (std::isfinite(ys[i])) {
            yMin = std::min(yMin, ys[i]);
            yMax = std::max(yMax, ys[i]);
        }
    }
    // Las series adicionales comparten la escala vertical
    for (int e : m_extraSeries) {
        const SeriesStore::Buffer& eb = m_store->buffer(e);
        const qsizetype en = eb.size();
        if (en == 0) {
            extraLast << qQNaN();
            continue;
        }
        const qsizetype e0 = std::max<qsizetype>(0, (std::lower_bound(eb.x.data(), eb.x.data() + en, tIni) - eb.x.data()) - 1);
        for (qsizetype i = e0; i < en; ++i) {
            if (std::isfinite(eb.y[i]) && eb.x[i] <= x1) {
                yMin = std::min(yMin, eb.y[i]);
                yMax = std::max(yMax, eb.y[i]);
            }
        }
        extraLast << eb.y[en - 1];
    }
    m_extraLast = extraLast;
    if (!std::isfinite(yMin)) {
        terminar();
        return;
    }
    const double datoMin = yMin;
    double span = yMax - yMin;
    if (span <= 0) {
        const double d = std::max(std::abs(yMax) * 0.05, 0.5);
        yMin -= d;
        yMax += d;
    } else {
        yMin -= span * kPadding;
        yMax += span * kPadding;
    }
    span = yMax - yMin;

    const double sx = w / (x1 - x0);
    const double sy = h / span;
    auto px = [&](double x) { return (x - x0) * sx; };
    auto py = [&](double y) { return h - (y - yMin) * sy; };

    // --- Puntos en píxeles, con diezmado mín/máx por columna ---
    auto construir = [&](const double* bx, const double* by, qsizetype desde, qsizetype hasta,
                         std::vector<QPointF>& out) {
        const qsizetype cuantos = hasta - desde;
        out.reserve(std::size_t(std::min<qsizetype>(cuantos, qsizetype(w * 2) + 4)));
        if (cuantos > qsizetype(w * 2)) {
            qsizetype col = -1;
            qsizetype iMin = 0, iMax = 0;
            auto volcar = [&] {
                if (col < 0)
                    return;
                const qsizetype a = std::min(iMin, iMax), b = std::max(iMin, iMax);
                out.emplace_back(px(bx[a]), py(by[a]));
                if (b != a)
                    out.emplace_back(px(bx[b]), py(by[b]));
            };
            for (qsizetype i = desde; i < hasta; ++i) {
                if (!std::isfinite(by[i]))
                    continue;
                const qsizetype c = qsizetype(std::floor(px(bx[i])));
                if (c != col) {
                    volcar();
                    col = c;
                    iMin = iMax = i;
                } else {
                    if (by[i] < by[iMin]) iMin = i;
                    if (by[i] > by[iMax]) iMax = i;
                }
            }
            volcar();
        } else {
            for (qsizetype i = desde; i < hasta; ++i)
                if (std::isfinite(by[i]))
                    out.emplace_back(px(bx[i]), py(by[i]));
        }
        Poly::dedupe(out);
    };
    construir(xs, ys, i0, n, m_pts);

    for (qsizetype k = 0; k < m_extraSeries.size(); ++k) {
        const SeriesStore::Buffer& eb = m_store->buffer(m_extraSeries[k]);
        const qsizetype en = eb.size();
        if (en == 0)
            continue;
        const qsizetype e0 = std::max<qsizetype>(0, (std::lower_bound(eb.x.data(), eb.x.data() + en, tIni) - eb.x.data()) - 1);
        const qsizetype e1 = std::upper_bound(eb.x.data(), eb.x.data() + en, x1) - eb.x.data();
        std::vector<QPointF> pts;
        construir(eb.x.data(), eb.y.data(), e0, e1, pts);
        Poly::strokeStrip(pts, float(m_lineWidth), m_extraVerts[std::size_t(k)]);
    }

    // --- Línea ---
    Poly::strokeStrip(m_pts, float(m_lineWidth), m_lineVerts);

    // --- Relleno con degradado vertical (alfa 110 arriba -> 0 en la base) ---
    const double base = py(datoMin);
    double arriba = base;
    for (const QPointF& p : m_pts)
        arriba = std::min(arriba, p.y());
    const double alto = base - arriba;
    const float r = float(m_lineColor.redF()), g = float(m_lineColor.greenF()),
                b = float(m_lineColor.blueF());
    // Con series adicionales no hay relleno (todas las líneas se leen igual)
    static const std::vector<QPointF> kSinPuntos;
    const std::vector<QPointF>& conRelleno = m_extraSeries.isEmpty() ? m_pts : kSinPuntos;
    m_fillVerts.reserve(conRelleno.size() * 2);
    for (const QPointF& p : conRelleno) {
        float a = kAlphaRelleno;
        if (alto > 1.0)
            a *= float(std::clamp(1.0 - (p.y() - arriba) / alto, 0.0, 1.0));
        // QSGVertexColorMaterial espera colores premultiplicados
        QSGGeometry::ColoredPoint2D sup;
        sup.set(float(p.x()), float(p.y()), uchar(r * a * 255.f), uchar(g * a * 255.f),
                uchar(b * a * 255.f), uchar(a * 255.f));
        QSGGeometry::ColoredPoint2D inf;
        inf.set(float(p.x()), float(base), 0, 0, 0, 0);
        m_fillVerts.push_back(sup);
        m_fillVerts.push_back(inf);
    }

    // --- Rejilla y etiquetas ---
    const Marcas mx = marcasBonitas(x0, x1, std::max(2, int(w / 90)));
    const Marcas my = marcasBonitas(yMin, yMax, std::max(2, int(h / 32)));
    QList<qreal> xp, yp;
    QStringList xl, yl;
    for (double v : mx.valores) {
        const float x = float(std::round(px(v)) + 0.5);
        m_gridVerts.push_back({x, 0.f});
        m_gridVerts.push_back({x, float(h)});
        xp << px(v);
        xl << QString::number(v, 'f', mx.decimales);
    }
    for (double v : my.valores) {
        const float y = float(std::round(py(v)) + 0.5);
        m_gridVerts.push_back({0.f, y});
        m_gridVerts.push_back({float(w), y});
        yp << py(v);
        yl << QString::number(v, 'f', my.decimales);
    }

    m_hasData = !m_pts.empty();
    m_lastValue = ys[n - 1];
    m_head = m_pts.empty() ? QPointF() : m_pts.back();
    setTicks(std::move(xp), std::move(xl), std::move(yp), std::move(yl));
    terminar();
}

// ------------------------------------------------------------------
// Subida a la GPU (hilo de render)
// ------------------------------------------------------------------
QSGNode* TelemetryPlot::updatePaintNode(QSGNode* old, UpdatePaintNodeData*)
{
    QSGNode* raiz = old;
    QSGGeometryNode *rejilla, *relleno, *linea;
    if (!raiz) {
        raiz = new QSGNode;
        rejilla = nuevoNodo(QSGGeometry::defaultAttributes_Point2D(), QSGGeometry::DrawLines,
                            new QSGFlatColorMaterial);
        rejilla->geometry()->setLineWidth(1.0f);
        relleno = nuevoNodo(QSGGeometry::defaultAttributes_ColoredPoint2D(),
                            QSGGeometry::DrawTriangleStrip, new QSGVertexColorMaterial);
        linea = nuevoNodo(QSGGeometry::defaultAttributes_Point2D(), QSGGeometry::DrawTriangleStrip,
                          new QSGFlatColorMaterial);
        raiz->appendChildNode(rejilla);
        raiz->appendChildNode(relleno);
        raiz->appendChildNode(linea);
        m_colorsDirty = true;
    } else {
        rejilla = static_cast<QSGGeometryNode*>(raiz->childAtIndex(0));
        relleno = static_cast<QSGGeometryNode*>(raiz->childAtIndex(1));
        linea = static_cast<QSGGeometryNode*>(raiz->childAtIndex(2));
    }

    // Un nodo de línea por serie adicional (hijos 3..)
    const int extras = int(m_extraVerts.size());
    while (raiz->childCount() > 3 + extras) {
        QSGNode* sobra = raiz->lastChild();
        raiz->removeChildNode(sobra);
        delete sobra;
    }
    while (raiz->childCount() < 3 + extras) {
        raiz->appendChildNode(nuevoNodo(QSGGeometry::defaultAttributes_Point2D(),
                                        QSGGeometry::DrawTriangleStrip, new QSGFlatColorMaterial));
        m_colorsDirty = true;
    }

    if (m_colorsDirty) {
        static_cast<QSGFlatColorMaterial*>(rejilla->material())->setColor(m_gridColor);
        static_cast<QSGFlatColorMaterial*>(linea->material())->setColor(m_lineColor);
        rejilla->markDirty(QSGNode::DirtyMaterial);
        linea->markDirty(QSGNode::DirtyMaterial);
        for (int k = 0; k < extras; ++k) {
            auto* nodo = static_cast<QSGGeometryNode*>(raiz->childAtIndex(3 + k));
            const QColor c = k < m_extraColors.size() ? m_extraColors[k] : m_lineColor;
            static_cast<QSGFlatColorMaterial*>(nodo->material())->setColor(c);
            nodo->markDirty(QSGNode::DirtyMaterial);
        }
        m_colorsDirty = false;
    }

    Poly::upload(rejilla->geometry(), m_gridVerts);
    Poly::upload(relleno->geometry(), m_fillVerts);
    Poly::upload(linea->geometry(), m_lineVerts);
    rejilla->markDirty(QSGNode::DirtyGeometry);
    relleno->markDirty(QSGNode::DirtyGeometry);
    linea->markDirty(QSGNode::DirtyGeometry);
    for (int k = 0; k < extras; ++k) {
        auto* nodo = static_cast<QSGGeometryNode*>(raiz->childAtIndex(3 + k));
        Poly::upload(nodo->geometry(), m_extraVerts[std::size_t(k)]);
        nodo->markDirty(QSGNode::DirtyGeometry);
    }
    return raiz;
}
