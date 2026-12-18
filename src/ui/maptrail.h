// AÑO: 2026 CREADOR: Christian Yael Ramírez León
//
// Traza de la trayectoria sobre el mapa GPS (geometría del scene graph).
//
// Las coordenadas de mundo en Web Mercator a zoom 18 son del orden de 10^7
// píxeles: en float32 perderían precisión. Por eso la traza se dibuja
// relativa a un origen (originX/originY) que fija el mapa, y solo esa resta
// se hace en double.

#pragma once

#include "trackstore.h"

#include <QColor>
#include <QPointF>
#include <QPointer>
#include <QQuickItem>
#include <QSGGeometry>

#include <vector>

class MapTrail : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(TrackStore* track READ track WRITE setTrack NOTIFY trackChanged)
    Q_PROPERTY(double originX READ originX WRITE setOriginX NOTIFY originChanged)
    Q_PROPERTY(double originY READ originY WRITE setOriginY NOTIFY originChanged)
    Q_PROPERTY(int zoom READ zoom WRITE setZoom NOTIFY zoomChanged)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY colorChanged)
    Q_PROPERTY(qreal lineWidth READ lineWidth WRITE setLineWidth NOTIFY lineWidthChanged)
    Q_PROPERTY(int pointCount READ pointCount NOTIFY pointCountChanged)

public:
    explicit MapTrail(QQuickItem* parent = nullptr);

    TrackStore* track() const { return m_track; }
    void setTrack(TrackStore* t);
    double originX() const { return m_originX; }
    void setOriginX(double v);
    double originY() const { return m_originY; }
    void setOriginY(double v);
    int zoom() const { return m_zoom; }
    void setZoom(int z);
    QColor color() const { return m_color; }
    void setColor(const QColor& c);
    qreal lineWidth() const { return m_lineWidth; }
    void setLineWidth(qreal w);
    int pointCount() const { return int(m_world.size()); }

    Q_INVOKABLE void limpiar();
    // Proyección Web Mercator (píxeles de mundo, teselas de 256 px)
    Q_INVOKABLE static double lonToX(double lon, int zoom);
    Q_INVOKABLE static double latToY(double lat, int zoom);

Q_SIGNALS:
    void trackChanged();
    void originChanged();
    void zoomChanged();
    void colorChanged();
    void lineWidthChanged();
    void pointCountChanged();

protected:
    void updatePolish() override;
    QSGNode* updatePaintNode(QSGNode* old, UpdatePaintNodeData*) override;

private:
    void onAppended(qsizetype primero);
    void reproyectar();
    void marcar();

    static constexpr std::size_t kMaxTraza = 4000;

    QPointer<TrackStore> m_track;
    double m_originX = 0.0, m_originY = 0.0;
    int m_zoom = 18;
    QColor m_color = QColor(0xC3, 0xCD, 0xD8);
    qreal m_lineWidth = 3.0;
    bool m_dirty = true;
    bool m_colorDirty = true;

    std::vector<GeoFix> m_geo;      // puntos aceptados (para re-proyectar)
    std::vector<QPointF> m_world;   // píxeles de mundo (double)
    std::vector<QSGGeometry::Point2D> m_verts;
};
