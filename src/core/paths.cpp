// AÑO: 2026 CREADOR: Ramírez León Christian Yael

#include "paths.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

namespace Paths {

namespace {
bool esBaseValida(const QString& dir)
{
    return !dir.isEmpty() && QFileInfo(dir + QStringLiteral("/assets")).isDir();
}
} // namespace

QString baseDir()
{
    static const QString dir = [] {
        const QString env = qEnvironmentVariable("CENTINELA_BASE_DIR");
        if (esBaseValida(env))
            return QDir(env).absolutePath();
#ifdef CENTINELA_DEFAULT_BASE_DIR
        const QString def = QStringLiteral(CENTINELA_DEFAULT_BASE_DIR);
        if (esBaseValida(def))
            return QDir(def).absolutePath();
#endif
        // Respaldo: buscar "assets" subiendo desde el ejecutable
        QDir d(QCoreApplication::applicationDirPath());
        for (int i = 0; i < 5; ++i) {
            if (esBaseValida(d.absolutePath()))
                return d.absolutePath();
            if (!d.cdUp())
                break;
        }
        return QCoreApplication::applicationDirPath();
    }();
    return dir;
}

QString assetsDir() { return baseDir() + QStringLiteral("/assets"); }
QString fontFile() { return assetsDir() + QStringLiteral("/fonts/Gotham-Book.otf"); }
QString logoFile() { return assetsDir() + QStringLiteral("/images/logo.png"); }
// Versión 1K del HDR: el prefiltrado IBL es mucho más rápido y los reflejos
// son indistinguibles del original 4K.
QString hdrEscena() { return assetsDir() + QStringLiteral("/hdr/iluminacion_estudio_1k.hdr"); }
QString modelo3D() { return baseDir() + QStringLiteral("/models/Cohete.glb"); }
QString configFile() { return baseDir() + QStringLiteral("/config_centinela.json"); }
QString logsDir() { return baseDir() + QStringLiteral("/logs"); }
QString mapasDir() { return baseDir() + QStringLiteral("/mapas_satelite"); }
QString extrasDir() { return baseDir() + QStringLiteral("/extras"); }

QString resolverDato(const QString& ruta)
{
    if (ruta.isEmpty() || QFileInfo(ruta).isAbsolute())
        return ruta;
    for (const QString& dir : {baseDir(), extrasDir()}) {
        const QString candidato = QDir(dir).filePath(ruta);
        if (QFileInfo::exists(candidato))
            return candidato;
    }
    return QDir(baseDir()).filePath(ruta);
}

} // namespace Paths
