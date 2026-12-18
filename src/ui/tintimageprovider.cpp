// AÑO: 2026 CREADOR: Christian Yael Ramírez León

#include "tintimageprovider.h"

#include <QColor>
#include <QPainter>

TintImageProvider::TintImageProvider(const QString& archivo)
    : QQuickImageProvider(QQuickImageProvider::Image)
    , m_archivo(archivo)
{
}

QImage TintImageProvider::requestImage(const QString& id, QSize* size, const QSize& requestedSize)
{
    // id = "RRGGBB/altura"
    const QStringList partes = id.split(QLatin1Char('/'));
    const QColor color(QLatin1Char('#') + partes.value(0));
    int altura = partes.value(1).toInt();
    if (requestedSize.height() > 0)
        altura = requestedSize.height();

    QImage base(m_archivo);
    if (base.isNull()) {
        if (size)
            *size = QSize();
        return {};
    }
    if (altura > 0)
        base = base.scaledToHeight(altura, Qt::SmoothTransformation);

    QImage tenido(base.size(), QImage::Format_ARGB32_Premultiplied);
    tenido.fill(Qt::transparent);
    QPainter p(&tenido);
    p.drawImage(0, 0, base);
    p.setCompositionMode(QPainter::CompositionMode_SourceIn);
    p.fillRect(tenido.rect(), color.isValid() ? color : QColor(Qt::white));
    p.end();

    if (size)
        *size = tenido.size();
    return tenido;
}
