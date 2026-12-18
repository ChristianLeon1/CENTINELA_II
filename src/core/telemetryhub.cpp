// AÑO: 2026 CREADOR: Ramírez León Christian Yael

#include "telemetryhub.h"

#include <QMutexLocker>

void HubBatch::clear()
{
    hasFrame = false;
    samples.clear();
    rates.clear();
    fixes.clear();
    lines.clear();
    linesCount = 0;
}

void TelemetryHub::publish(Packet&& p)
{
    QMutexLocker lock(&m_mutex);
    HubBatch& b = m_pending;

    ++b.linesCount;
    b.lines.push_back(std::move(p.line));
    if (b.lines.size() > kMaxLines)
        b.lines.pop_front();

    if (!p.valid)
        return;

    b.hasFrame = true;
    b.frame = std::move(p.frame);
    b.velZ = p.velZ;
    b.fix = p.fix;
    b.recibidos = p.recibidos;
    b.perdidos = p.perdidos;

    // Si la interfaz se detuviera mucho tiempo, se descartan las muestras más
    // antiguas en lugar de crecer sin límite.
    if (b.samples.size() >= kMaxSamples)
        b.samples.erase(b.samples.begin(), b.samples.begin() + kMaxSamples / 2);
    b.samples.push_back(p.sample);

    if (p.rate)
        b.rates.push_back(*p.rate);
    if (p.fix)
        b.fixes.push_back({b.frame.lat, b.frame.lon, b.frame.altRel});
}

void TelemetryHub::take(HubBatch& out)
{
    out.clear();  // conserva la capacidad reservada de los contenedores
    QMutexLocker lock(&m_mutex);
    std::swap(out, m_pending);
}
