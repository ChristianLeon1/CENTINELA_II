// AÑO: 2026 CREADOR: Ramírez León Christian Yael
//
// Rutas centrales del proyecto. Ningún otro módulo calcula rutas a mano.
//
// La carpeta base es la raíz del repositorio (la misma que usa la versión
// Python): así ambas versiones comparten assets/, models/, mapas_satelite/,
// logs/ y config_centinela.json. Se puede forzar con CENTINELA_BASE_DIR.

#pragma once

#include <QString>

namespace Paths {

QString baseDir();
QString assetsDir();
QString fontFile();
QString logoFile();
QString hdrEscena();
QString modelo3D();
QString configFile();
QString logsDir();
QString mapasDir();
QString extrasDir();
// Ruta relativa -> se busca en la carpeta raíz y luego en extras/
QString resolverDato(const QString& ruta);

} // namespace Paths
