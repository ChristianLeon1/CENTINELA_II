// AÑO: 2026 CREADOR: Christian Yael Ramírez León

#include "trackstore.h"

void TrackStore::append(const std::vector<GeoFix>& nuevos)
{
    if (nuevos.empty())
        return;
    if (m_points.size() + nuevos.size() > kMax) {
        // Muy improbable (horas de vuelo): se reinicia la traza
        m_points.clear();
        Q_EMIT cleared();
    }
    const qsizetype primero = qsizetype(m_points.size());
    m_points.insert(m_points.end(), nuevos.begin(), nuevos.end());
    Q_EMIT appended(primero);
}

void TrackStore::clear()
{
    m_points.clear();
    Q_EMIT cleared();
}
