// AÑO: 2026 CREADOR: Christian Yael Ramírez León
//
// Utilidades de geometría 2D para el scene graph de Qt Quick.
//
// El ancho de línea > 1 px no está garantizado en OpenGL core / Vulkan, así
// que las polilíneas gruesas se extruyen en la CPU como una tira de
// triángulos (con uniones en inglete) y la GPU solo rasteriza. Con MSAA
// activado en la ventana los bordes quedan suavizados.

#pragma once

#include <QPointF>
#include <QSGGeometry>

#include <cstring>
#include <vector>

namespace Poly {

// Elimina puntos consecutivos casi iguales (evita normales indefinidas).
void dedupe(std::vector<QPointF>& pts, double eps = 0.05);

// Tira de triángulos (DrawTriangleStrip) para una polilínea de grosor `ancho`.
void strokeStrip(const std::vector<QPointF>& pts, float ancho,
                 std::vector<QSGGeometry::Point2D>& out);

// Copia `v` a la geometría del nodo y lo marca como modificado.
template <typename T>
void upload(QSGGeometry* g, const std::vector<T>& v)
{
    g->allocate(int(v.size()));
    if (!v.empty())
        std::memcpy(g->vertexData(), v.data(), v.size() * sizeof(T));
}

} // namespace Poly
