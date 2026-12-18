// AÑO: 2026 CREADOR: Christian Yael Ramírez León
//
// Gráfica de telemetría en tiempo real, renderizada en la GPU.
//
// - Es un QQuickItem con nodos del scene graph (sin QPainter, sin raster en
//   CPU): la línea, el relleno con degradado y la rejilla son geometría que
//   el hilo de render sube a la tarjeta gráfica.
// - Los datos viven en SeriesStore (una copia por serie); la gráfica solo
//   calcula los vértices de la ventana visible, y únicamente si está visible
//   y hubo muestras nuevas.
// - Diezmado por columna de píxel (mín/máx) cuando hay más puntos que píxeles.
// - Las etiquetas de los ejes se exponen como listas para que QML las dibuje
//   con texto de campo de distancia (también en GPU).

#pragma once

#include <QColor>
#include <QPointF>
#include <QPointer>
#include <QQuickItem>
#include <QSGGeometry>
#include <QStringList>

#include <vector>

#include "seriesstore.h"

class TelemetryPlot : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(SeriesStore* store READ store WRITE setStore NOTIFY storeChanged)
    Q_PROPERTY(int serie READ serie WRITE setSerie NOTIFY serieChanged)
    Q_PROPERTY(double windowSeconds READ windowSeconds WRITE setWindowSeconds NOTIFY windowSecondsChanged)
    Q_PROPERTY(QColor lineColor READ lineColor WRITE setLineColor NOTIFY lineColorChanged)
    Q_PROPERTY(QColor gridColor READ gridColor WRITE setGridColor NOTIFY gridColorChanged)
    Q_PROPERTY(qreal lineWidth READ lineWidth WRITE setLineWidth NOTIFY lineWidthChanged)
    // Series adicionales dibujadas como líneas (sin relleno) con la misma
    // escala vertical que la principal. Con extras, la principal tampoco
    // lleva relleno para que todas se lean igual.
    Q_PROPERTY(QList<int> extraSeries READ extraSeries WRITE setExtraSeries NOTIFY extraSeriesChanged)
    Q_PROPERTY(QList<QColor> extraColors READ extraColors WRITE setExtraColors NOTIFY extraColorsChanged)
    Q_PROPERTY(QList<qreal> extraLastValues READ extraLastValues NOTIFY dataUpdated)

    Q_PROPERTY(bool hasData READ hasData NOTIFY dataUpdated)
    Q_PROPERTY(double lastValue READ lastValue NOTIFY dataUpdated)
    Q_PROPERTY(QPointF head READ head NOTIFY dataUpdated)
    Q_PROPERTY(QList<qreal> xTickPos READ xTickPos NOTIFY ticksChanged)
    Q_PROPERTY(QStringList xTickLabels READ xTickLabels NOTIFY ticksChanged)
    Q_PROPERTY(QList<qreal> yTickPos READ yTickPos NOTIFY ticksChanged)
    Q_PROPERTY(QStringList yTickLabels READ yTickLabels NOTIFY ticksChanged)

public:
    explicit TelemetryPlot(QQuickItem* parent = nullptr);

    SeriesStore* store() const { return m_store; }
    void setStore(SeriesStore* s);
    int serie() const { return m_serie; }
    void setSerie(int s);
    double windowSeconds() const { return m_window; }
    void setWindowSeconds(double w);
    QColor lineColor() const { return m_lineColor; }
    void setLineColor(const QColor& c);
    QColor gridColor() const { return m_gridColor; }
    void setGridColor(const QColor& c);
    qreal lineWidth() const { return m_lineWidth; }
    void setLineWidth(qreal w);
    QList<int> extraSeries() const { return m_extraSeries; }
    void setExtraSeries(const QList<int>& s);
    QList<QColor> extraColors() const { return m_extraColors; }
    void setExtraColors(const QList<QColor>& c);
    QList<qreal> extraLastValues() const { return m_extraLast; }

    bool hasData() const { return m_hasData; }
    double lastValue() const { return m_lastValue; }
    QPointF head() const { return m_head; }
    QList<qreal> xTickPos() const { return m_xTickPos; }
    QStringList xTickLabels() const { return m_xTickLabels; }
    QList<qreal> yTickPos() const { return m_yTickPos; }
    QStringList yTickLabels() const { return m_yTickLabels; }

Q_SIGNALS:
    void storeChanged();
    void serieChanged();
    void windowSecondsChanged();
    void lineColorChanged();
    void gridColorChanged();
    void lineWidthChanged();
    void extraSeriesChanged();
    void extraColorsChanged();
    void dataUpdated();
    void ticksChanged();

protected:
    void updatePolish() override;
    QSGNode* updatePaintNode(QSGNode* old, UpdatePaintNodeData*) override;
    void geometryChange(const QRectF& nueva, const QRectF& vieja) override;
    void itemChange(ItemChange cambio, const ItemChangeData& valor) override;

private:
    void requestRebuild();
    void onStoreChanged(quint32 mascara);
    void setTicks(QList<qreal> xp, QStringList xl, QList<qreal> yp, QStringList yl);

    QPointer<SeriesStore> m_store;
    int m_serie = 0;
    double m_window = 30.0;
    QColor m_lineColor = QColor(0x9D, 0xB7, 0xCE);
    QColor m_gridColor = QColor(0x41, 0x4A, 0x54);
    qreal m_lineWidth = 2.2;
    QList<int> m_extraSeries;
    QList<QColor> m_extraColors;
    QList<qreal> m_extraLast;
    std::vector<std::vector<QSGGeometry::Point2D>> m_extraVerts;

    bool m_dirty = true;
    bool m_colorsDirty = true;
    bool m_hasData = false;
    double m_lastValue = 0.0;
    QPointF m_head;
    QList<qreal> m_xTickPos, m_yTickPos;
    QStringList m_xTickLabels, m_yTickLabels;

    // Vértices calculados en updatePolish (hilo GUI) y copiados a la GPU en
    // updatePaintNode (hilo de render, con el hilo GUI bloqueado).
    std::vector<QPointF> m_pts;
    std::vector<QSGGeometry::Point2D> m_lineVerts;
    std::vector<QSGGeometry::ColoredPoint2D> m_fillVerts;
    std::vector<QSGGeometry::Point2D> m_gridVerts;
};
