# CENTINELA II — versión C++ / Qt Quick

Port de la estación terrena (Python/PySide6) a C++20 con Qt 6. El objetivo es
**concurrencia real** (sin GIL) y que **todo el dibujo se haga en la GPU dedicada**.

Documentación técnica completa (protocolo, arquitectura, módulos, configuración):
[docs/DOCUMENTACION_TECNICA.md](docs/DOCUMENTACION_TECNICA.md)

## Dependencias (Fedora)

```bash
sudo dnf install cmake ninja-build gcc-c++ \
    qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtquick3d-devel \
    qt6-qtserialport-devel qt6-qtshadertools-devel
```

## Compilar y ejecutar

```bash
cd CENTINELA_II
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/centinela            # pantalla completa tras el Pre-Flight
./build/centinela --ventana  # ventana maximizada
./build/centinela --vulkan   # backend Vulkan en lugar de OpenGL
QSG_INFO=1 ./build/centinela # Qt imprime GPU, API y render loop usados
```

> El ejecutable es `./build/centinela` (en minúsculas). `build/Centinela/` es solo el
> módulo QML generado al compilar, no se ejecuta.

### Tras actualizar Qt (p. ej. `dnf upgrade`)

El binario usa API privada de Qt y queda atado a la versión menor con la que se compiló.
Si Fedora actualiza Qt (6.10 → 6.11, etc.), el programa deja de abrir con:

```
/lib64/libQt6Qml.so.6: version `Qt_6.10_PRIVATE_API' not found
```

Solución: recompilar desde cero (no hace falta reinstalar nada).

```bash
rm -rf build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Si además faltan o están dañados los paquetes, reinstálalos:

```bash
sudo dnf reinstall cmake ninja-build gcc-c++ \
    qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtquick3d-devel \
    qt6-qtserialport-devel qt6-qtshadertools-devel
```

Probado con Qt 6.11.2, CMake 4.3 y GCC 16 en Fedora 45.

Todos los datos viven en **esta misma carpeta**: `assets/`, `models/`, `mapas_satelite/`,
`extras/` (CSV de simulación), `logs/` y `config_centinela.json`. La ruta queda fija al
compilar; para otra ubicación: `CENTINELA_BASE_DIR=/ruta ./build/centinela`. Un CSV de
simulación con ruta relativa se busca en la carpeta raíz y luego en `extras/`.

### Lanzador de escritorio

Al configurar con CMake se genera `centinela.desktop` (desde `packaging/centinela.desktop.in`)
con las rutas absolutas de esta carpeta. Para que aparezca en el menú de aplicaciones:

```bash
cp centinela.desktop ~/.local/share/applications/
update-desktop-database ~/.local/share/applications   # opcional
```

Clic derecho en el ícono ofrece "Abrir en ventana" y "Abrir con Vulkan". Si mueves la
carpeta del proyecto, vuelve a ejecutar `cmake -S . -B build` y copia otra vez el `.desktop`.

Claves opcionales nuevas en el JSON: `"fps_ui"` (reloj de la interfaz, 60 por defecto) y
`"graphics_api"` (`"opengl"` o `"vulkan"`).

## Arquitectura

| Hilo | Qué hace |
|------|----------|
| GUI | Bindings QML y lógica ligera. Vacía el `TelemetryHub` una vez por cuadro. |
| Render (scene graph) | Sube geometría/texturas y dibuja en la GPU vía RHI (OpenGL o Vulkan), sincronizado con vsync. |
| SerialWorker | Puerto serial, parseo de tramas (25/28 col.), log CSV, simulación y reconexión. |
| Pool de Qt | Decodificación de teselas del mapa, triangulación de `Shape`, duración de CSV. |

- **Sin una señal por paquete**: el worker publica en `TelemetryHub` (mutex de
  nanosegundos) y la interfaz toma el lote completo con un intercambio O(1).
- **GPU**: `DRI_PRIME=1` selecciona la Radeon dedicada; MSAA 4x en la ventana. Al
  arrancar se imprime `[GPU] OpenGL · <modelo>` y se muestra en el encabezado.

| Antes (Python) | Ahora (C++) | Render |
|---|---|---|
| pyqtgraph | `TelemetryPlot` (`QQuickItem` + nodos del scene graph) | GPU |
| QPainter: velocímetro, brújula, altímetro, anillo, LED | QML `Shape` con `CurveRenderer` | GPU |
| Leaflet en QtWebEngine (Chromium, GPU desactivada) | `GpsMap.qml` + `MapTrail` con las mismas teselas locales | GPU |
| Trayectoria 3D proyectada con numpy + QPainter | `TrajectoryGeometry` en Qt Quick 3D | GPU |
| QQuickWidget (visor 3D, dos instancias) | Un solo `View3D` reubicado entre vistas | GPU |
| QPlainTextEdit (monitor serial) | `ListView` virtualizado + `SerialLogModel` | GPU |

## Estructura

```
src/main.cpp              Arranque: GPU/RHI, fuente, tema, hilo serial, motor QML
src/core/                 Sin dependencia de la interfaz
  paths                   Rutas (compartidas con la versión Python)
  configmanager           JSON de configuración (singleton QML "Config")
  telemetria              Esquemas de trama, parseo, estimadores de velocidad/tasa
  telemetryhub            Intercambio worker -> GUI
  serialworker            Hilo de comunicaciones
src/ui/                   Tipos C++ expuestos a QML
  theme                   Paletas claro/oscuro (singleton "Theme")
  backend                 Puente QML <-> worker (singleton "Backend")
  seriesstore, trackstore Datos de gráficas y de la traza GPS
  telemetryplot, polyline Gráfica GPU
  maptrail                Traza sobre el mapa
  trajectorygeometry      Geometría 3D de la trayectoria
  linesetgeometry         Segmentos 3D (rejilla y ejes)
  seriallogmodel          Modelo del monitor serial
  tintimageprovider       Logo teñido con el color del tema
qml/                      Interfaz (Main, Preflight, MainView, paneles y componentes)
```
