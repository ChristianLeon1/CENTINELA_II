// AÑO: 2026 CREADOR: Ramírez León Christian Yael
//
// Punto de intercambio entre el hilo del worker serial y el hilo GUI.
//
// El worker NO emite una señal por paquete (eso inundaría la cola de eventos
// del hilo GUI a tasas altas). En su lugar publica aquí, bajo un mutex que
// solo se retiene unos nanosegundos, y la interfaz vacía el lote completo una
// vez por cuadro con take(): un intercambio O(1) de contenedores.

#pragma once

#include "telemetria.h"

#include <QMutex>
#include <QString>

#include <deque>
#include <optional>
#include <vector>

struct PlotSample
{
    double t, presion, temp, volt, corr, alt, vel;
    double velX, velY, velZ3, velMag;   // integradas de las aceleraciones
};

struct RateSample
{
    double t, rate;
};

struct GeoFix
{
    double lat, lon, alt;
};

struct RawLine
{
    qint64 msecs;   // hora local de recepción (ms desde epoch)
    QString text;
};

// Lote de datos acumulado desde el último take()
struct HubBatch
{
    bool hasFrame = false;
    Tele::Frame frame;      // último paquete válido
    double velZ = 0.0;
    bool fix = false;
    qint64 recibidos = 0;
    qint64 perdidos = 0;

    std::vector<PlotSample> samples;    // una muestra por paquete
    std::vector<RateSample> rates;      // paquetes/s cada 0.25 s de misión
    std::vector<GeoFix> fixes;          // posiciones con fix GPS válido
    std::deque<RawLine> lines;          // monitor serial (acotado)
    qint64 linesCount = 0;              // líneas recibidas (incluye descartadas)

    void clear();
};

struct Packet
{
    RawLine line;
    bool valid = false;
    Tele::Frame frame;
    double velZ = 0.0;
    bool fix = false;
    qint64 recibidos = 0;
    qint64 perdidos = 0;
    PlotSample sample{};
    std::optional<RateSample> rate;
};

class TelemetryHub
{
public:
    static constexpr std::size_t kMaxLines = 2000;
    static constexpr std::size_t kMaxSamples = 1u << 18;

    // Hilo del worker
    void publish(Packet&& p);

    // Hilo GUI: deja en `out` todo lo pendiente (out se vacía antes)
    void take(HubBatch& out);

private:
    QMutex m_mutex;
    HubBatch m_pending;
};
