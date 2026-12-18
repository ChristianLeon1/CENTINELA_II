// AÑO: 2026 CREADOR: Christian Yael Ramírez León
//
// El logo es monocromo: se tiñe con el color de texto del tema activo.
// Uso en QML:  source: "image://tint/RRGGBB/<altura>"
// Se genera una sola vez por tema (asíncrono, en el hilo de carga de
// imágenes) y luego vive en la GPU como textura.

#pragma once

#include <QQuickImageProvider>

class TintImageProvider : public QQuickImageProvider
{
public:
    explicit TintImageProvider(const QString& archivo);
    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override;

private:
    QString m_archivo;
};
