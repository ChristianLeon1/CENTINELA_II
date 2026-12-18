// AÑO: 2026 CREADOR: Christian Yael Ramírez León

#include "seriesstore.h"

#include <algorithm>

void SeriesStore::Buffer::append(double t, double v)
{
    if (x.size() >= cap) {
        const std::size_t mitad = cap / 2;
        x.erase(x.begin(), x.end() - std::ptrdiff_t(mitad));
        y.erase(y.begin(), y.end() - std::ptrdiff_t(mitad));
    }
    x.push_back(t);
    y.push_back(v);
}

SeriesStore::SeriesStore(QObject* parent)
    : QObject(parent)
{
    for (auto& b : m_buffers) {
        b.cap = 8192;
        b.x.reserve(b.cap);
        b.y.reserve(b.cap);
    }
    // Tasa de paquetes: sin ventana deslizante, se ve el vuelo completo
    m_buffers[Paquetes].cap = 65536;
}

void SeriesStore::append(int serie, double t, double v)
{
    Buffer& b = m_buffers[serie];
    if (!b.x.empty() && t < b.x.back())
        b.clear();  // reinicio de aviónica: el tiempo retrocede
    b.append(t, v);
}

void SeriesStore::clearAll()
{
    for (auto& b : m_buffers)
        b.clear();
    Q_EMIT changed((1u << NumSeries) - 1);
}
