// AÑO: 2026 CREADOR: Christian Yael Ramírez León
//
// Buffers de las series de telemetría (hilo GUI). Una sola copia de cada
// serie, compartida por todas las gráficas que la muestran (la versión
// Python duplicaba los buffers por panel).

#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include <vector>

class SeriesStore : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Lo crea Backend")

public:
    enum Serie {
        Altitud,
        Velocidad,
        Presion,
        Temp,
        Voltaje,
        Corriente,
        VelX,       // integradas de las aceleraciones
        VelY,
        VelZ,
        VelMag,
        Paquetes,   // debe ser la última serie "por paquete" (máscara en Backend)
        NumSeries
    };
    Q_ENUM(Serie)

    // Buffer creciente con compactación: conserva las últimas `cap` muestras.
    struct Buffer
    {
        std::vector<double> x, y;
        std::size_t cap = 8192;
        void append(double t, double v);
        void clear() { x.clear(); y.clear(); }
        qsizetype size() const { return qsizetype(x.size()); }
    };

    explicit SeriesStore(QObject* parent = nullptr);

    const Buffer& buffer(int serie) const { return m_buffers[serie]; }
    // Si el tiempo retrocede (reinicio de aviónica) la serie se reinicia.
    void append(int serie, double t, double v);
    void notifyChanged(quint32 mascara) { Q_EMIT changed(mascara); }
    Q_INVOKABLE void clearAll();

Q_SIGNALS:
    void changed(quint32 mascara);  // bit i = serie i

private:
    Buffer m_buffers[NumSeries];
};
