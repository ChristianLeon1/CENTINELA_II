# CENTINELA II — Documentación técnica

Estación terrena para la recepción, visualización y registro de telemetría de la
aviónica CENTINELA II. Versión 2.0.0, C++20 / Qt 6 (Qt Quick + Qt Quick 3D).

Autor: Christian Yael Ramírez León · ORBITAL · 2026

---

## Índice

1. [Propósito y alcance](#1-propósito-y-alcance)
2. [Requisitos, compilación y ejecución](#2-requisitos-compilación-y-ejecución)
3. [Estructura del proyecto](#3-estructura-del-proyecto)
4. [Arquitectura](#4-arquitectura)
5. [Protocolo de telemetría](#5-protocolo-de-telemetría)
6. [Telecomandos](#6-telecomandos)
7. [Registro de vuelo (CSV)](#7-registro-de-vuelo-csv)
8. [Modo simulación](#8-modo-simulación)
9. [Módulos C++](#9-módulos-c)
10. [API expuesta a QML (`Backend`)](#10-api-expuesta-a-qml-backend)
11. [Interfaz de usuario](#11-interfaz-de-usuario)
12. [Configuración (`config_centinela.json`)](#12-configuración-config_centinelajson)
13. [Rendimiento y GPU](#13-rendimiento-y-gpu)
14. [Guía de extensión](#14-guía-de-extensión)
15. [Limitaciones conocidas](#15-limitaciones-conocidas)
16. [Solución de problemas](#16-solución-de-problemas)

---

## 1. Propósito y alcance

La aplicación:

- Recibe tramas de telemetría por **puerto serial** (radio enlace / USB) o las
  reproduce desde un **CSV** (simulación).
- Muestra en tiempo real orientación 3D (cuaterniones), altitud, velocidad
  vertical, aceleraciones, brújula, posición GPS sobre mapa satelital offline,
  trayectoria 3D, estados del sistema y gráficas de telemetría.
- Envía **telecomandos** a la aviónica y permite escribir datos libres al puerto.
- Registra cada vuelo en un CSV en `logs/`.

Funciona completamente **sin internet**: mapas, modelo 3D, fuentes e iluminación
son archivos locales.

## 2. Requisitos, compilación y ejecución

### 2.1 Dependencias (Fedora)

```bash
sudo dnf install cmake ninja-build gcc-c++ \
    qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtquick3d-devel \
    qt6-qtserialport-devel qt6-qtshadertools-devel
```

Versión mínima de Qt: **6.7** (probado con 6.10). Módulos usados: Core, Gui, Qml,
Quick, QuickControls2, Quick3D, SerialPort, Concurrent.

Acceso al puerto serial: el usuario debe pertenecer al grupo `dialout`
(`sudo usermod -aG dialout $USER`, y volver a iniciar sesión).

### 2.2 Compilar

Desde la carpeta del proyecto:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

El ejecutable queda en `build/centinela`. Durante la configuración CMake:

- Fija la **carpeta de datos** (`CENTINELA_DEFAULT_BASE_DIR`) a la carpeta del
  proyecto.
- Genera `centinela.desktop` a partir de `packaging/centinela.desktop.in` con las
  rutas absolutas del ejecutable, la carpeta y el ícono.

### 2.3 Ejecutar

| Comando | Efecto |
|---|---|
| `./build/centinela` | Pre-Flight y, al lanzar, pantalla completa |
| `./build/centinela --ventana` | Ventana maximizada en lugar de pantalla completa |
| `./build/centinela --vulkan` | Render con Vulkan en lugar de OpenGL |
| `QSG_INFO=1 ./build/centinela` | Qt imprime GPU, API y render loop usados |

Variables de entorno:

| Variable | Uso |
|---|---|
| `CENTINELA_BASE_DIR` | Carpeta de datos alternativa (debe contener `assets/`) |
| `DRI_PRIME` | Si no está definida, la app usa `1` (GPU dedicada en equipos híbridos) |
| `QSG_RENDER_LOOP` | Si no está definida, la app usa `threaded` |

### 2.4 Lanzador de escritorio

```bash
cp centinela.desktop ~/.local/share/applications/
```

La app declara `desktopFileName = "centinela"` y el ícono `assets/images/logo.png`,
por lo que el entorno de escritorio asocia la ventana con el lanzador. El menú
contextual del ícono ofrece "Abrir en ventana" y "Abrir con Vulkan". Si se mueve
la carpeta del proyecto hay que reconfigurar CMake y copiar de nuevo el `.desktop`.

### 2.5 Resolución de la carpeta de datos

`Paths::baseDir()` usa, en orden, la primera opción que contenga `assets/`:

1. `CENTINELA_BASE_DIR`
2. La ruta fijada al compilar (carpeta del proyecto)
3. Subir hasta 5 niveles desde la carpeta del ejecutable

## 3. Estructura del proyecto

```
CENTINELA_II/
├── CMakeLists.txt            Construcción
├── centinela.desktop         Lanzador (generado por CMake)
├── packaging/                Plantilla del lanzador
├── src/
│   ├── main.cpp              Arranque: GPU/RHI, fuente, tema, hilo serial, motor QML
│   ├── core/                 Lógica sin dependencia de la interfaz
│   └── ui/                   Tipos C++ expuestos a QML
├── qml/                      Interfaz (módulo QML "Centinela")
├── assets/
│   ├── fonts/Gotham-Book.otf Tipografía
│   ├── hdr/                  Iluminación IBL (se usa la versión 1k)
│   ├── images/logo.png       Logo (se tiñe con el color del tema)
│   └── leaflet/              Restos de la versión Python (no usado)
├── models/Cohete.glb         Modelo 3D del vehículo
├── mapas_satelite/18/X/Y.jpg Teselas satelitales offline, zoom 18
├── extras/                   CSV de prueba y scripts auxiliares de la versión Python
├── tools/                    Scripts de descarga de teselas
├── logs/                     Registros de vuelo y de consola (se crea solo)
└── config_centinela.json     Configuración (se crea al lanzar)
```

## 4. Arquitectura

### 4.1 Hilos

| Hilo | Responsabilidad |
|---|---|
| **GUI** | Bindings QML y lógica ligera. Vacía el `TelemetryHub` una vez por cuadro. |
| **Render (scene graph)** | Sube geometría y texturas, dibuja en la GPU vía RHI (OpenGL/Vulkan) sincronizado con vsync. |
| **SerialWorker** | Puerto serial, parseo, registro CSV, simulación, reconexión. Prioridad alta. |
| **Pool de Qt** | Decodificación de teselas, triangulación de `Shape`, duración de CSV. |

### 4.2 Flujo de datos

```
Puerto serial / CSV
        │
        ▼
SerialWorker (hilo propio)
  ├─ separa líneas, valida UTF-8, divide por comas
  ├─ Tele::parseTrama()  → Frame
  ├─ estimadores: velocidad vertical, paquetes/s
  ├─ escribe logs/log_vuelo_*.csv
  └─ TelemetryHub::publish(Packet)        ← mutex de nanosegundos
                │
                ▼
Backend (hilo GUI)
  ├─ reloj de cuadro (fps_ui, 60 Hz): take() → lote completo
  │     series de gráficas, traza GPS, monitor serial,
  │     propiedades rápidas  ──► fastChanged
  └─ reloj lento (2 Hz): estados, baterías, detalle ──► slowChanged
                │
                ▼
QML (bindings) ──► scene graph ──► GPU
```

Principios:

- **Sin una señal por paquete.** El worker no emite señales por dato; solo
  publica en el hub. La interfaz toma todo lo acumulado con un intercambio O(1)
  de contenedores (`std::swap`).
- **Re-evaluación acotada.** Las propiedades se agrupan en dos señales
  (`fastChanged`, `slowChanged`): los bindings se recalculan como mucho una vez
  por cuadro.
- **Acotamiento de memoria.** El hub guarda máx. 2000 líneas de monitor y
  2^18 muestras; si la GUI se detuviera, descarta lo más antiguo.
- **Páginas ocultas no trabajan.** Las gráficas solo recalculan vértices si son
  visibles y hubo datos nuevos; el monitor serial acumula aparte mientras no se ve.

### 4.3 Comunicación GUI ↔ worker

Las acciones de la interfaz viajan como señales en cola (cruzan de hilo):

| Señal de `Backend` | Slot de `SerialWorker` |
|---|---|
| `connectRequested(port, baud)` | `startConnection` |
| `adoptOrConnectRequested(port, baud)` | `adoptOrConnect` (reutiliza el puerto abierto en el Pre-Flight) |
| `disconnectRequested()` | `stopConnection` |
| `commandRequested(cmd)` | `sendCommand` |
| `simulationRequested(path, speed, start)` | `runSimulation` |
| `repeatSimulationRequested()` | `repeatSimulation` |

En sentido inverso solo viajan eventos poco frecuentes: `statusUpdate(msg, categoría)`
y `portListUpdated(lista)`.

## 5. Protocolo de telemetría

### 5.1 Formato de línea

Texto ASCII/UTF-8, campos separados por coma, terminado en `\n`. Se ignoran los
espacios alrededor de cada campo. Las líneas con UTF-8 inválido se descartan. Si se
acumulan más de 8192 bytes sin salto de línea, el búfer se purga (ruido).

El esquema se elige por el **número de columnas**: 25 o 28. Cualquier otro número
se muestra en el monitor serial pero no se procesa.

### 5.2 Trama de 28 columnas (aviónica extendida)

| Idx | Campo | Tipo | Descripción |
|---:|---|---|---|
| 0 | `q1` | real | Cuaternión, componente x |
| 1 | `q2` | real | Cuaternión, componente y |
| 2 | `q3` | real | Cuaternión, componente z |
| 3 | `q0` | real | Cuaternión, componente w (escalar) |
| 4–6 | `ax`, `ay`, `az` | real | Aceleraciones |
| 7 | `alt_amsl` | real | Altitud barométrica sobre el nivel del mar (m) |
| 8 | `alt_rel` | real | Altitud relativa al punto de lanzamiento (m) |
| 9 | `alt_max` | real | Altitud máxima calculada por la aviónica (m) |
| 10 | `temp` | real | Temperatura (°C) |
| 11 | `num_sat` | entero | Satélites GPS |
| 12 | `lat` | real | Latitud (grados decimales) |
| 13 | `lon` | real | Longitud (grados decimales) |
| 14 | `alt_gps` | real | Altitud GPS (m) |
| 15–17 | `hora_gps_h/m/s` | entero | Hora del GPS |
| 18 | `compass` | real | Rumbo de la brújula (°) |
| 19 | `ultimo_comando` | texto | Último comando recibido por la aviónica |
| 20 | `fase_actual` | entero | Etapa de la FSM (ver 5.4) |
| 21 | `origen_disparo` | texto | Origen del disparo de recuperación |
| 22 | `edo_sd` | entero | Estado de la micro SD (≠0 = OK) |
| 23 | `estado_mosfet` | entero | Estado del MOSFET (≠0 = activo) |
| 24 | `vbat` | real | Voltaje de batería (V) |
| 25 | `current` | real | Corriente (mA) |
| 26 | `bat_porcentaje` | entero | Batería de la aviónica (%) |
| 27 | `t_mision` | real | Tiempo de misión (s) |

### 5.3 Trama de 25 columnas (CSV nuevo / Arduino)

Igual que la de 28 pero **sin** `alt_gps`, `edo_sd` y `estado_mosfet`:

`q1, q2, q3, q0, ax, ay, az, alt_amsl, alt_rel, alt_max, temp, num_sat, lat, lon,
hora_gps_h, hora_gps_m, hora_gps_s, compass, ultimo_comando, fase_actual,
origen_disparo, vbat, current, bat_porcentaje, t_mision`

En esta trama `alt_gps = alt_amsl`, `edo_sd = 1` y `estado_mosfet = 0`.

### 5.4 Reglas de conversión

- Reales: equivalente a `float()` de Python (`std::from_chars`), admite `+` inicial.
- Enteros: `round(float(x))` con redondeo bancario.
- Si un campo no se puede convertir, la trama se descarta y se emite un aviso
  (máximo 5 avisos/s; los demás se cuentan como "+N similares").
- **Resolución de altitud:** se guarda cuántos decimales trae `alt_rel`
  (`Frame::altRelDecimales`); la interfaz muestra la altura con exactamente esa
  resolución.
- **Presión:** la trama no la trae; se reconstruye desde `alt_amsl` con la
  atmósfera estándar (troposfera ISA):
  `P = 1013.25 · (1 − 2.25577·10⁻⁵ · h)^5.25588` hPa.

### 5.5 Etapas de misión (`fase_actual`)

| Valor | Etapa | Estilo en la interfaz |
|---:|---|---|
| 0 | RAMPA / ESPERA | neutro |
| 1 | ASCENSO | advertencia |
| 2 | APOGEO | acento |
| 3 | DESPLIEGUE | peligro |
| 4 | DESCENSO FINAL | éxito |
| otro | DESCONOCIDO | neutro |

### 5.6 Fix GPS

Una posición es válida si `num_sat ≥ 5` (`Tele::MIN_SAT_FIX`) y `(lat, lon) ≠ (0, 0)`.
Solo las posiciones válidas se agregan a la traza del mapa y a la trayectoria 3D.

### 5.7 Valores derivados

| Valor | Cálculo |
|---|---|
| Velocidad vertical | Regresión lineal por mínimos cuadrados de `alt_rel` contra `t_mision` en una ventana de 1 s (mín. 3 muestras). Se reinicia si el tiempo retrocede. |
| Paquetes/s | Diferencia del contador de paquetes sobre una ventana de 1 s de tiempo de misión; una muestra cada 0.25 s. |
| Velocidad por eje (X, Y, Z) | `Tele::IntegradorVelocidad`, en el worker, por paquete (ver 5.8). |
| Magnitud de velocidad | √(vx² + vy² + vz²) de la anterior. |
| Altura máxima registrada | Máximo de `alt_rel` (≥ 0) desde el inicio o desde la última limpieza de vista. Lo calcula la estación, independiente de `alt_max`. |

### 5.8 Velocidades integradas de las aceleraciones

1. La aceleración del sensor se rota al marco del mundo con el cuaternión de la trama.
2. Se le resta un **sesgo en el marco del mundo**. Arranca en `(0, 0, g)` si la
   primera muestra trae gravedad (`|a| > g/2`) o en `0` si la aceleración ya es
   lineal (como en `data_5_original.csv`, donde en reposo `|a| ≈ 0.04 m/s²`). Se
   re-estima en cada reposo (constante de 2 s), así que sirve para ambos tipos de
   sensor y absorbe errores de calibración.
3. Integración por trapecio.

Correcciones contra la deriva:

| Corrección | Regla |
|---|---|
| Reposo (ZUPT) | La desviación de `|a|` en 1 s es < 0.15 m/s², su media coincide con la de reposo (±0.6) **y** la velocidad barométrica es < 0.5 m/s → velocidad = 0. El barómetro evita confundir el reposo con un descenso a velocidad constante bajo paracaídas, donde la aceleración también es ≈ 0. En fase 0 no se exige el barómetro, pero sí la aceleración quieta: la bandera de etapa cambia con retraso y el arranque del motor ocurre todavía en fase 0. |
| Eje Z | Filtro complementario con la velocidad barométrica (constante de 2 s). |
| Plano horizontal | El cuaternión de una IMU sin magnetómetro no apunta al norte, así que X/Y no se comparan con el GPS componente a componente. Se corrige la **rapidez** horizontal hacia la velocidad sobre el suelo del GPS (haversine entre posiciones consecutivas, ≥ 4 satélites, constante de 3 s), conservando la dirección integrada. |
| Reinicio de aviónica / huecos | Tiempo que retrocede → 0; huecos de más de 1 s no se integran. |

Resultado sobre `data_5_original.csv` (vuelo real, 4 025 s):

| Tramo | \|v\| máx. | \|v\| medio |
|---|---:|---:|
| Ascenso (393–414 s) | 157.7 m/s (barométrica: 163) | 91.3 m/s |
| En suelo, quieto (600–3 400 s) | 0.2 m/s | 0.00 m/s |

Antes de esta corrección la velocidad crecía ~9.8 m/s cada segundo con el CanSat
quieto: se restaba una gravedad que estos datos ya no traen.

## 6. Telecomandos

Cada comando se envía como texto seguido de `\n`.

| Botón | Código | Descripción |
|---|---:|---|
| Reset | `0` | Reset |
| Localización | `1` | Ráfaga de localización a 2.4 kHz |
| (interruptor Ahorro) | `3` / `4` | Activar / desactivar modo ahorro |
| Iniciar T. misión | `5` | Iniciar tiempo de misión |
| Abortar misión | `8` | Abortar misión |
| Desplegar paracaídas | `9` | Desplegar paracaídas |
| Abrir recuperación | `10` | Abrir sistema de recuperación |
| Cerrar recuperación | `11` | Cerrar sistema de recuperación |

Además:

- **Comando libre** (panel de telecomandos): envía el texto escrito + `\n`.
- **Entrada del monitor serial** (pestaña Status de misión): envía el texto con el
  fin de línea elegido: LF, CR, CR+LF o ninguno.

Si el puerto no está abierto, el worker responde "Error: No conectado." en la consola.

## 7. Registro de vuelo (CSV)

Al conectar un puerto (no en reconexiones automáticas ni en simulación) se crea
`logs/log_vuelo_AAAAMMDD_HHMMSS.csv`:

- Encabezado: `Contador_Paquetes_GS, Q1_x, Q2_y, Q3_z, Q0_w, Acc_x, Acc_y, Acc_z,
  Altitud_AMSL, Altitud_Relativa, Altitud_Maxima, Temperatura, Num_Sat, Latitud,
  Longitud, Hora_GPS, Minutos_GPS, Segundos_GPS, Brujula, Ultimo_Comando,
  Estado_Sistema, Origen_Disparo, Voltaje_V, Corriente_mA, Bateria_Pct,
  Tiempo_Segundos, Velocidad_Calculada_Z`
- Cada fila: contador de la estación + **la trama tal como llegó** + velocidad
  vertical calculada (3 decimales). Fin de línea `\r\n`.
- Se hace `flush` cada 100 paquetes y al cerrar.

Nota: el encabezado describe la trama de 25 columnas; con tramas de 28 columnas
las filas tienen 30 campos (el lector de simulación lo reconoce).

## 8. Modo simulación

Reproduce un CSV respetando el tiempo de misión (última columna).

Formatos de línea aceptados (por número de campos no vacíos):

| Campos | Interpretación |
|---:|---|
| 25 / 28 | Trama directa |
| 27 | Log de la estación (contador + 25 + vel. Z) |
| 30 | Log antiguo de la estación (contador + 28 + vel. Z) |

Se ignoran las líneas de encabezado (contienen `g_qI`, `Contador_Paquetes_GS`,
`Q1_x` o `altitudAMSL`).

Funcionamiento:

- **Temporización:** cada paquete se agenda con un `QTimer` preciso según
  `t_mision / velocidad`. Hasta 200 paquetes atrasados se emiten por paso. Si la
  trama no trae tiempo, se envía uno cada ~16 ms. Si el tiempo retrocede
  (reinicio de aviónica), el reloj se re-ancla.
- **Velocidad:** ×0.25 a ×32.
- **Iniciar desde:** las tramas previas al instante elegido se descartan sin
  procesarse (como adelantar un video). La duración total se calcula en el pool
  de hilos (`Tele::duracionCsv`) y tolera reinicios de tiempo.
- **Ruta del archivo:** si es relativa se busca en la carpeta raíz y luego en
  `extras/`.
- Al simular se cierra el puerto serial y no se escribe log de vuelo; el inicio
  (archivo, velocidad, punto de inicio) y el fin (duración real, t. misión final)
  quedan en el registro de la consola (ver 11.5).
- **Repetir simulación** limpia las gráficas y trayectorias y reinicia desde el
  mismo punto de inicio.

## 9. Módulos C++

### 9.1 `src/core` (sin dependencia de la interfaz)

| Módulo | Responsabilidad |
|---|---|
| `paths` | Rutas de datos: `baseDir`, `assetsDir`, `fontFile`, `logoFile`, `hdrEscena`, `modelo3D`, `configFile`, `logsDir`, `mapasDir`, `extrasDir`, `resolverDato`. |
| `configmanager` | Singleton QML `Config`. Lee y escribe `config_centinela.json` (escritura atómica con `QSaveFile`). `update()` relee el archivo antes de mezclar: el archivo es la fuente de verdad. |
| `telemetria` | Namespace `Tele`: `Frame`, esquemas 25/28, `parseTrama`, `extraerTramaCsv`, `tiempoTrama`, `gpsFixValido`, `presionDesdeAltitud`, `etapaNombre`, `formatoTiempo`, `duracionCsv`, `EstimadorVelocidad`, `EstimadorTasa`, `RelojCSV`. |
| `telemetryhub` | Intercambio worker → GUI: `Packet` (lo que publica el worker) y `HubBatch` (lo que toma la GUI). |
| `serialworker` | Hilo de comunicaciones (ver 9.3). |

### 9.2 `src/ui` (tipos expuestos a QML)

| Módulo | Tipo QML | Responsabilidad |
|---|---|---|
| `backend` | `Backend` (singleton) | Puente con el worker, relojes de cuadro y lento, propiedades de telemetría, acciones. |
| `theme` | `Theme` (singleton) | Paletas oscuro/claro. Todo color de la interfaz sale de aquí. |
| `seriesstore` | `SeriesStore` | Una copia por serie (Altitud, Velocidad, Presión, Temp, Voltaje, Corriente, VelX, VelY, VelZ, VelMag, Paquetes); búfer con compactación (8192 muestras). Se reinicia si el tiempo retrocede. |
| `trackstore` | `TrackStore` | Posiciones con fix GPS válido. |
| `seriallogmodel` | `SerialLogModel` | Modelo de lista acotado (2000 líneas) del monitor serial; pausa, marca de tiempo, tasa. |
| `telemetryplot` + `polyline` | `TelemetryPlot` | Gráfica GPU como `QQuickItem` con nodos del scene graph; diezmado mín/máx por píxel; expone etiquetas de ejes para QML. Admite series adicionales (`extraSeries`, `extraColors`) dibujadas como líneas con escala vertical común. |
| `maptrail` | `MapTrail` | Traza sobre el mapa en Web Mercator zoom 18, relativa a un origen local (evita perder precisión en float32). |
| `trajectorygeometry` | `TrajectoryGeometry` | Geometría Quick 3D de la trayectoria (X = Este, Y = Altitud, Z = −Norte); origen en el primer fix. |
| `linesetgeometry` | `LineSetGeometry` | Segmentos 3D (rejilla y ejes). |
| `tintimageprovider` | `image://tint/RRGGBB/<alto>` | Tiñe el logo monocromo con el color del tema. |

### 9.3 `SerialWorker`

- **Detección de puertos:** en Linux observa `/dev` con `QFileSystemWatcher` (en
  otros sistemas sondea cada 2 s). Filtra los `ttyS*`.
- **Conexión:** abre en lectura/escritura, limpia búferes, reinicia la sesión y
  abre el log CSV. Detiene la simulación si estaba activa.
- **Reconexión automática:** ante `ResourceError` (cable desconectado) cierra el
  puerto y espera; cuando el puerto reaparece, reconecta en 1 s **sin** reiniciar
  la sesión ni el log ("Continuando vuelo...").
- **Adopción:** al lanzar en modo serial, si el Pre-Flight dejó el puerto abierto
  lo reutiliza; si no, conecta.
- **Lectura:** acumula bytes, procesa cada línea completa y conserva el resto.

## 10. API expuesta a QML (`Backend`)

### 10.1 Propiedades rápidas (`fastChanged`, cada cuadro con datos)

`hasData`, `q0..q3`, `altRel`, `altDecimales`, `altMaxRegistrada`, `altGps`,
`velZ`, `ax`, `ay`, `az`, `yaw`, `tMision`, `lat`, `lon`, `numSat`, `fix`,
`horaGps`, `recibidos`, `perdidos`.

### 10.2 Propiedades lentas (`slowChanged`, 2 Hz)

`hasSlowData`, `etapa`, `etapaEstilo`, `sd`, `mosfet`, `gpsFix`, `origenDisparo`,
`ultimoComando`, `vbat`, `current`, `bat`, `temp`, `altMax`, `tMisionLento`,
`numSatLento`, `pcBattery` (−1 = sin batería; leído de `/sys/class/power_supply/BAT*`
cada 2 s).

### 10.3 Enlace y recursos

`ports`, `statusMessage`, `statusCategory` (`success`/`warning`/`danger`/vacío), `connected`,
`configPort`, `configBaud`, `simulationMode`, `simLabel`, `gpuInfo`, `series`,
`track`, `serialLog`, `modelUrl`, `hdrUrl`, `mapsUrl`, `logoAvailable`,
`baseDirUrl`, `minSatFix`.

### 10.4 Métodos invocables

| Método | Uso |
|---|---|
| `requestConnect(port, baud)` / `requestDisconnect()` | Enlace serial |
| `sendCommand(texto, mensajeConsola)` | Escribe `texto` al puerto |
| `setSavingMode(bool)` | Envía `3` / `4` |
| `repeatSimulation()` | Limpia la vista y repite |
| `clearView()` | Borra gráficas, trazas y altura máxima |
| `launch()` | Aplica la configuración guardada e inicia serial o simulación |
| `computeCsvDuration(ruta)` | Asíncrono → señal `csvDurationReady(ruta, duración)` |
| `formatTime(seg)` | `123.4` → `"02:03.4"` |
| `activateClosingAnimation(nodo)` | Detiene las animaciones del modelo y ejecuta la llamada "Cierre" si existe |

Señales adicionales: `statusLine(línea)` (monitor del Pre-Flight), `consoleEvent(hora, mensaje, categoría)` (historial de la consola), `viewCleared()`.

## 11. Interfaz de usuario

### 11.1 Ventana raíz (`Main.qml`)

Contiene el Pre-Flight y, al lanzar, la estación (`MainView`) mediante dos
`Loader`. El **visor 3D es una sola instancia** que se reubica entre el
Pre-Flight, la pestaña General y Navegación (el `.glb` se carga una vez). La
calibración 3D (mapeos, inversiones, offsets) vive en la ventana raíz y la
comparten ambas vistas.

### 11.2 Pre-Flight (`Preflight.qml`), ventana fija de 1000×760

| Cuadrante | Contenido |
|---|---|
| Configuración 3D | Para Pitch, Roll y Yaw: eje del sensor (X/Y/Z), offset en grados e inversión |
| Modelo 3D | Visor con flechas de los ejes del sensor (X rojo, Y verde, Z azul) y leyenda; reflejan al instante el mapeo y la inversión |
| Comunicación & modo | Modo de operación. **Serial:** puerto, baudrate y botón *Establecer conexión*. **Simulación:** archivo CSV, velocidad y punto de inicio |
| Monitor serial | Mensajes de estado del enlace |

*Establecer configuración y lanzar* guarda todo en el JSON y abre la estación.

**Mapeo de orientación.** El mapeo y las inversiones forman una matriz `M` de
permutación con signos: la fila *i* (eje del modelo en Qt Quick 3D: X = pitch,
Y = yaw, Z = roll) toma el eje `p[i]` del sensor con signo `s[i]`. Una rotación `R`
del sensor se ve en el modelo como `R' = M·R·Mᵀ`, que para un cuaternión `(w, v)` es:

```
w' = w
v' = det(M) · M·v          det(M) = paridad(p) · s₀ · s₁ · s₂
```

El factor `det(M)` es necesario porque el eje de rotación es un pseudovector:
invertir un solo eje o intercambiar dos es un reflejo (`det = −1`) y, sin el
factor, el modelo gira al revés en algunos ejes. El resultado se normaliza.

- Cada eje del sensor se asigna **exactamente una vez**: al elegir un eje ya
  ocupado, los dos ángulos se intercambian. Un mapeo guardado con ejes repetidos
  se restablece a X/Y/Z.
- Invertir los tres ejes a la vez no cambia la orientación (`det = −1` lo
  compensa). Para un sensor que reporta la rotación inversa está la opción
  **Conjugar cuaternión** (`v' → −v'`).
- Los offsets se aplican como rotación fija del modelo (corrección de montaje),
  después del cambio de ejes.
- La leyenda del visor indica si se corrigió un reflejo o si se conjuga.

### 11.3 Estación (`MainView.qml`)

| Pestaña | Contenido |
|---|---|
| **General** | Mapa GPS + telecomandos (≈41 % del ancho), visor 3D + altímetro, franja de paquetes (resumen 50 % / gráfica 50 %) + cinemática, estados + gráficas compactas |
| **Gráficas** | Altitud, velocidad vertical (barométrica), presión, temperatura, voltaje, corriente, velocidad por eje X/Y/Z (tres líneas en una gráfica) y magnitud de velocidad, integradas de las aceleraciones |
| **Status de misión** | Columna izquierda (40 %): estados, paquetes, detalle de telemetría. Derecha (60 %): telecomandos y monitor serial con entrada para enviar datos |
| **Navegación** | Visor 3D, trayectoria 3D y dinámica (velocímetro, aceleraciones, brújula) |

Fuera de General se muestra una franja de resumen (`PanelResumen`).

Barra inferior (`BottomBar`): puerto y baud, conectar/desconectar, repetir
simulación, interruptor de ahorro, consola de estado (ocupa todo el espacio
libre), batería de la aviónica y batería del PC.

### 11.4 Componentes visuales

| Componente | Descripción |
|---|---|
| `Altimetro` | Barra vertical de 0 a 2000 m. Nunca muestra valores negativos. Muestra la altura con la resolución del paquete y la máxima registrada (texto y marca roja). |
| `GpsMap` | Teselas `mapas_satelite/18/X/Y.jpg` cargadas de forma asíncrona, traza y marcador. Recuadro con LAT, LON, ALT, SAT, HORA y estado del fix. |
| `Visor3D` | Quick 3D con IBL (HDR o cielo procedural), sombras, MSAA, rejilla que se desplaza con la altitud, cámara orbital. |
| `Trajectory3D` | Trayectoria GPS en 3D. |
| `PlotCard` | Envoltorio de `TelemetryPlot` con título, valor actual y ejes. |
| `Speedometer`, `Compass`, `DonutChart`, `LedIndicator` | Indicadores dibujados con `Shape` + `CurveRenderer` (GPU). |
| `C*` (`CButton`, `CField`, `CCombo`, …) | Controles con el estilo del tema. |

### 11.5 Consola y avisos de misión

La consola de la barra inferior muestra el último mensaje (el texto ocupa todo el
ancho del recuadro) con su color: verde
(éxito), ámbar (aviso), rojo (error), gris (informativo). Un mensaje informativo
**no tapa** un aviso o error de hace menos de 5 s; queda igual en el historial.
Al hacer clic se abre el **historial** (últimos 500 mensajes con hora); el número
rojo indica avisos y errores sin leer.

| Mensaje | Tipo | Origen |
|---|---|---|
| Conectado a … / Reconectado a … | éxito | Worker |
| Error al abrir … | error | Worker (puerto ocupado, permisos) |
| Cable desconectado. Esperando … | error | Worker (`ResourceError`) |
| Puerto … detectado. Reconectando en 1s… | aviso | Worker |
| Desconectado manualmente / Error: No conectado | info / error | Worker |
| Longitud de paquete incorrecta: N campos (se esperan 25 o 28) | aviso | Worker |
| Error de formato en campo X (idx N) | aviso | Worker |
| Buffer serial purgado por exceso de ruido | aviso | Worker |
| Grabando en … / Error creando CSV | éxito / error | Worker |
| Iniciando simulación: archivo · velocidad xN · desde mm:ss.s | éxito | Worker |
| Fin de la simulación · velocidad · duración real · t. misión final | info | Worker |
| Archivo no encontrado | error | Worker |
| Sin datos válidos desde hace N s | error | Backend: enlace activo y 3 s sin tramas válidas |
| Recepción de datos restablecida | éxito | Backend |
| Fix GPS perdido / adquirido | aviso / éxito | Backend (transición) |
| Sin mapa offline para lat, lon (tesela 18/X/Y) | aviso | Backend: falta la tesela de la posición con fix |
| Falla de micro SD en la aviónica / recuperada | error / éxito | Backend (`edo_sd`) |
| Batería de la aviónica baja: N % | error | Backend (≤ 20 %, se rearma al subir a 25 %) |
| Reinicio de aviónica detectado | aviso | Backend (`t_mision` retrocede más de 1 s) |

**Registro persistente:** cada mensaje se guarda además en
`logs/consola_AAAAMMDD_HHMMSS.log` (uno por sesión, desde el Pre-Flight) con fecha
y hora en milisegundos, por ejemplo:

```
2026-12-12 03:26:55.105 [SUCCESS] Iniciando simulación: sim.csv · velocidad x2 · desde 00:01.0
2026-12-12 03:26:57.579 [INFO] Fin de la simulación · velocidad x2 · duración real 00:02.5 · t. misión final 5.95 s
```

Así queda constancia de cuándo se hizo cada simulación (y cada repetición), con
qué archivo, velocidad y punto de inicio.

Los avisos del worker se limitan a 5 por segundo; el último aviso suprimido se
publica al vencer el intervalo con el número de avisos agrupados, así nunca se
pierde el error más reciente. Los avisos del Backend solo se emiten en las
transiciones, no en cada paquete.

## 12. Configuración (`config_centinela.json`)

Se crea en la carpeta raíz al lanzar desde el Pre-Flight.

| Clave | Tipo | Defecto | Descripción |
|---|---|---|---|
| `puerto` | texto | `""` | Último puerto elegido |
| `baudrate` | entero | `115200` | Velocidad del puerto |
| `is_simulation` | bool | `false` | Modo de operación |
| `archivo_simulacion` | texto | — | CSV de simulación |
| `velocidad_simulacion` | real | `1.0` | Factor de reproducción |
| `inicio_simulacion` | real | `0` | Segundo de inicio |
| `map_pitch` / `map_roll` / `map_yaw` | `"X"`/`"Y"`/`"Z"` | X / Y / Z | Eje del sensor de cada ángulo |
| `invert_pitch` / `invert_roll` / `invert_yaw` | bool | `false` | Inversión |
| `offset_pitch` / `offset_roll` / `offset_yaw` | real | `0` | Corrección en grados |
| `conjugar_q` | bool | `false` | Conjugar el cuaternión (sensor con rotación inversa) |
| `tema` | texto | `"oscuro"` | `"oscuro"` o `"claro"` |
| `fps_ui` | entero | `60` | Reloj de la interfaz (10–240) |
| `graphics_api` | texto | `"opengl"` | `"opengl"` o `"vulkan"` |
| `altitud_inicial` | real | `2240` | Heredada; ya no se edita ni se usa |

## 13. Rendimiento y GPU

- `DRI_PRIME=1` selecciona la GPU dedicada; al arrancar se imprime
  `[GPU] <API> · <modelo>` y se muestra en el encabezado.
- Render loop `threaded`: el hilo GUI nunca espera a la GPU.
- MSAA 4× en la ventana, vsync activo.
- Gráficas, indicadores, mapa, traza y texto se dibujan en el scene graph (sin
  QPainter ni raster en CPU).
- El monitor serial es un `ListView` virtualizado: solo existen delegados para
  las líneas visibles.
- Se usa el HDR de 1k: el prefiltrado IBL es mucho más rápido que con el 4k y el
  resultado es prácticamente igual.

## 14. Guía de extensión

**Agregar un campo a la trama**

1. Añadir el miembro en `Tele::Frame` (`telemetria.h`).
2. Insertarlo en el esquema correspondiente (`kEsquema25` / `kEsquema28`) y
   ajustar el `static_assert` y el `switch` de columnas si cambia el número.
3. Si debe registrarse con nombre propio, actualizar `csvHeader()`.
4. Exponerlo en `Backend` (propiedad rápida o lenta) y asignarlo en
   `onFrameTick` u `onSlowTick`.

**Agregar un telecomando:** añadir una fila
`[texto, código, descripción, variante]` al arreglo `botones` de
`PanelComandos.qml`. Variantes: `""` o `"danger"`.

**Agregar una gráfica:** nueva entrada en `SeriesStore::Serie` (antes de
`Paquetes`, que debe ser la última serie por paquete), añadirla en
`Backend::onFrameTick` (y en `PlotSample` si viene de la trama), y una definición
en `defs` de `PanelGraficas.qml`. El color se define en `Theme`. Para varias
líneas en una gráfica: `extras`, `coloresExtra` y `nombres` en la definición.

**Agregar un color:** nueva entrada en la paleta de `theme.cpp` (valor oscuro y
claro) y su `Q_PROPERTY` en `theme.h`.

**Ampliar el mapa:** `tools/descargar_mapa.py` descarga teselas de zoom 18 a
`mapas_satelite/`.

## 15. Limitaciones conocidas

- **Paquetes perdidos:** el contador `perdidos` existe en toda la cadena, pero el
  worker nunca lo incrementa (la trama no trae un número de paquete con el cual
  detectar huecos). Siempre muestra 0.
- **`extras/telemetria_esfm_ordenada.csv`** tiene un formato antiguo de 28
  columnas (contador, aceleraciones, cuaterniones, hora como `hh:mm:ss`, etc.)
  que no corresponde al esquema actual de 28 columnas. Al simularlo, las tramas
  se rechazan por error de formato. Para pruebas hay que usar un log generado
  por esta estación (`logs/`) o una trama de 25/28 columnas del esquema actual.
- **Velocidades integradas:** en vuelo siguen teniendo error. El eje Z está
  acotado por el barómetro y la rapidez horizontal por el GPS, pero la dirección
  horizontal (X/Y) es relativa al rumbo inicial de la IMU, no al norte. Con GPS
  de pocos satélites la corrección horizontal es tan ruidosa como el propio GPS.
- **Altímetro:** escala fija de 0 a 2000 m.
- **Mapa:** solo zoom 18 y solo la zona descargada; fuera de ella no hay fondo.
- **Visor 3D:** la rejilla baja 5 unidades de escena por metro de altitud (escala
  visual, no métrica) y está dimensionada para cubrir la vista hasta 2 500 m
  (`alturaMaxRejilla` en `Visor3D.qml`); por encima se ve el fondo sin rejilla.

## 16. Solución de problemas

| Síntoma | Causa probable / solución |
|---|---|
| El puerto no aparece | Permisos: agregar el usuario a `dialout`. Los `ttyS*` se ocultan a propósito. |
| "Error al abrir …" | Otro programa tiene el puerto abierto (monitor de Arduino, etc.). |
| "Cable desconectado. Esperando…" | Reconexión automática activa; se reanuda sola al volver a conectar. |
| "Error de formato en campo X (idx N)" | La trama trae un valor no numérico en ese campo, o el esquema no coincide. |
| No se ve el modelo 3D | Falta `models/Cohete.glb` o la carpeta de datos no es la correcta (ver 2.5). |
| Mapa gris | Faltan las teselas de esa zona en `mapas_satelite/18/`. |
| Fuente distinta | Falta `assets/fonts/Gotham-Book.otf`. |
| `ninja: manifest still dirty` | La carpeta `build/` fue configurada desde otra ruta: borrarla y reconfigurar. |
| Rendimiento bajo | Comprobar con `QSG_INFO=1` que se use la GPU dedicada; probar `--vulkan`. |
