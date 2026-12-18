// AÑO: 2026 CREADOR: Christian Yael Ramírez León

#include "backend.h"

#include "configmanager.h"
#include "paths.h"
#include "serialworker.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFuture>
#include <QJSEngine>
#include <QtConcurrent/QtConcurrentRun>
#include <QDateTime>
#include <QtDebug>

#include <algorithm>
#include <cmath>

Backend::Backend(QObject* parent)
    : QObject(parent)
    , m_series(new SeriesStore(this))
    , m_track(new TrackStore(this))
    , m_log(new SerialLogModel(this))
{
    // Reloj de cuadro: vacía el hub y actualiza lo que cambia rápido. El
    // render en sí lo hace el hilo del scene graph sincronizado con el vsync.
    const int fps = std::clamp(ConfigManager::instance()->get(QStringLiteral("fps_ui"), 60).toInt(), 10, 240);
    m_frameTimer.setTimerType(Qt::PreciseTimer);
    m_frameTimer.setInterval(1000 / fps);
    connect(&m_frameTimer, &QTimer::timeout, this, &Backend::onFrameTick);

    m_slowTimer.setInterval(500);
    connect(&m_slowTimer, &QTimer::timeout, this, &Backend::onSlowTick);
}

Backend* Backend::instance()
{
    static Backend* s = new Backend();
    return s;
}

Backend* Backend::create(QQmlEngine*, QJSEngine*)
{
    QJSEngine::setObjectOwnership(instance(), QJSEngine::CppOwnership);
    return instance();
}

void Backend::attach(TelemetryHub* hub, SerialWorker* worker)
{
    m_hub = hub;

    connect(this, &Backend::connectRequested, worker, &SerialWorker::startConnection);
    connect(this, &Backend::adoptOrConnectRequested, worker, &SerialWorker::adoptOrConnect);
    connect(this, &Backend::disconnectRequested, worker, &SerialWorker::stopConnection);
    connect(this, &Backend::commandRequested, worker, &SerialWorker::sendCommand);
    connect(this, &Backend::simulationRequested, worker, &SerialWorker::runSimulation);
    connect(this, &Backend::repeatSimulationRequested, worker, &SerialWorker::repeatSimulation);

    connect(worker, &SerialWorker::statusUpdate, this, &Backend::onStatus);
    connect(worker, &SerialWorker::portListUpdated, this, &Backend::onPorts);

    m_pcBattery = leerBateriaPc();
    m_frameTimer.start();
    m_slowTimer.start();
}

void Backend::setGpuInfo(const QString& s)
{
    if (s == m_gpuInfo)
        return;
    m_gpuInfo = s;
    Q_EMIT gpuInfoChanged();
}

// ------------------------------------------------------------------
// Recursos
// ------------------------------------------------------------------
QUrl Backend::modelUrl() const { return QUrl::fromLocalFile(Paths::modelo3D()); }

QUrl Backend::hdrUrl() const
{
    if (!QFileInfo::exists(Paths::hdrEscena())) {
        qWarning() << "[3D] ADVERTENCIA: no existe" << Paths::hdrEscena() << "; se usa cielo procedural.";
        return {};
    }
    return QUrl::fromLocalFile(Paths::hdrEscena());
}

QString Backend::mapsUrl() const { return QUrl::fromLocalFile(Paths::mapasDir()).toString(); }
bool Backend::logoAvailable() const { return QFileInfo::exists(Paths::logoFile()); }
QUrl Backend::baseDirUrl() const { return QUrl::fromLocalFile(Paths::baseDir()); }
int Backend::minSatFix() const { return Tele::MIN_SAT_FIX; }

// ------------------------------------------------------------------
// Relojes
// ------------------------------------------------------------------
void Backend::onFrameTick()
{
    if (!m_hub)
        return;
    m_hub->take(m_batch);

    // Series de las gráficas: una muestra por paquete
    quint32 mascara = 0;
    if (!m_batch.samples.empty()) {
        for (const PlotSample& s : m_batch.samples) {
            m_altMaxRegistrada = std::max(m_altMaxRegistrada, s.alt);
            m_series->append(SeriesStore::Altitud, s.t, s.alt);
            m_series->append(SeriesStore::Velocidad, s.t, s.vel);
            m_series->append(SeriesStore::Presion, s.t, s.presion);
            m_series->append(SeriesStore::Temp, s.t, s.temp);
            m_series->append(SeriesStore::Voltaje, s.t, s.volt);
            m_series->append(SeriesStore::Corriente, s.t, s.corr);
            m_series->append(SeriesStore::VelX, s.t, s.velX);
            m_series->append(SeriesStore::VelY, s.t, s.velY);
            m_series->append(SeriesStore::VelZ, s.t, s.velZ3);
            m_series->append(SeriesStore::VelMag, s.t, s.velMag);
        }
        mascara |= (1u << SeriesStore::Paquetes) - 1;
    }
    if (!m_batch.rates.empty()) {
        for (const RateSample& r : m_batch.rates)
            m_series->append(SeriesStore::Paquetes, r.t, r.rate);
        mascara |= 1u << SeriesStore::Paquetes;
    }
    if (mascara)
        m_series->notifyChanged(mascara);

    if (!m_batch.fixes.empty())
        m_track->append(m_batch.fixes);

    if (m_batch.linesCount > 0)
        m_log->append(m_batch.lines, m_batch.linesCount);
    m_log->tick();

    if (m_batch.hasFrame) {
        const Tele::Frame& f = m_batch.frame;
        m_hasData = true;
        m_q0 = f.q0;
        m_q1 = f.q1;
        m_q2 = f.q2;
        m_q3 = f.q3;
        m_altRel = f.altRel;
        m_altDecimales = f.altRelDecimales;
        m_horaGps = f.horaGps();
        m_altGps = f.altGps;
        m_velZ = m_batch.velZ;
        m_ax = f.ax;
        m_ay = f.ay;
        m_az = f.az;
        m_yaw = f.compass;
        m_tMision = f.tMision;
        m_lat = f.lat;
        m_lon = f.lon;
        m_numSat = f.numSat;
        m_fix = m_batch.fix;
        m_recibidos = int(m_batch.recibidos);
        m_perdidos = int(m_batch.perdidos);

        m_ultimo = f;
        m_ultimoFix = m_batch.fix;
        m_slowDirty = true;
        m_tUltimaTrama.start();
        vigilarTrama(f, m_batch.fix);
        Q_EMIT fastChanged();
    }
}

// ------------------------------------------------------------------
// Vigilancia de la misión: genera avisos en la consola solo en las
// transiciones (no repite el mismo mensaje en cada paquete)
// ------------------------------------------------------------------
void Backend::vigilarTrama(const Tele::Frame& f, bool fix)
{
    if (m_avisoSinDatos) {
        m_avisoSinDatos = false;
        publicar(QStringLiteral("Recepción de datos restablecida."), QStringLiteral("success"));
    }

    // Reinicio de aviónica: el tiempo de misión retrocede
    if (m_tienePrevio && f.tMision < m_tMisionPrevio - 1.0)
        publicar(QStringLiteral("Reinicio de aviónica detectado: t. misión %1 s → %2 s")
                     .arg(m_tMisionPrevio, 0, 'f', 1)
                     .arg(f.tMision, 0, 'f', 1),
                 QStringLiteral("warning"));
    m_tMisionPrevio = f.tMision;
    m_tienePrevio = true;

    // Fix GPS
    if (m_fixPrevio >= 0 && int(fix) != m_fixPrevio) {
        if (fix)
            publicar(QStringLiteral("Fix GPS adquirido (%1 satélites).").arg(f.numSat), QStringLiteral("success"));
        else
            publicar(QStringLiteral("Fix GPS perdido (%1 satélites, mínimo %2).").arg(f.numSat).arg(Tele::MIN_SAT_FIX),
                     QStringLiteral("warning"));
    }
    m_fixPrevio = int(fix);

    // Micro SD de la aviónica
    const int sd = f.edoSd != 0 ? 1 : 0;
    if (m_sdPrevio >= 0 && sd != m_sdPrevio)
        publicar(sd ? QStringLiteral("Micro SD de la aviónica recuperada.")
                    : QStringLiteral("Falla de micro SD en la aviónica."),
                 sd ? QStringLiteral("success") : QStringLiteral("danger"));
    else if (m_sdPrevio < 0 && !sd)
        publicar(QStringLiteral("Falla de micro SD en la aviónica."), QStringLiteral("danger"));
    m_sdPrevio = sd;

    // Batería de la aviónica (histéresis 20 % / 25 %)
    if (!m_avisoBateria && f.bat <= 20) {
        m_avisoBateria = true;
        publicar(QStringLiteral("Batería de la aviónica baja: %1 %.").arg(f.bat), QStringLiteral("danger"));
    } else if (m_avisoBateria && f.bat >= 25) {
        m_avisoBateria = false;
    }

    // Mapa offline: ¿existe la tesela de la posición actual?
    if (fix) {
        const double n = double(1 << kZoomMapa);
        const double latRad = f.lat * M_PI / 180.0;
        const qint64 tx = qint64(std::floor((f.lon + 180.0) / 360.0 * n));
        const qint64 ty = qint64(std::floor((1.0 - std::asinh(std::tan(latRad)) / M_PI) / 2.0 * n));
        const qint64 clave = (tx << 32) | (ty & 0xffffffff);
        if (clave != m_teselaPrevia) {
            m_teselaPrevia = clave;
            const QString ruta = QStringLiteral("%1/%2/%3/%4.jpg")
                                     .arg(Paths::mapasDir()).arg(kZoomMapa).arg(tx).arg(ty);
            const bool falta = !QFileInfo::exists(ruta);
            if (falta && !m_teselaFaltaba)
                publicar(QStringLiteral("Sin mapa offline para %1, %2 (tesela %3/%4/%5).")
                             .arg(f.lat, 0, 'f', 6).arg(f.lon, 0, 'f', 6)
                             .arg(kZoomMapa).arg(tx).arg(ty),
                         QStringLiteral("warning"));
            else if (!falta && m_teselaFaltaba)
                publicar(QStringLiteral("Mapa offline disponible de nuevo."), QStringLiteral("info"));
            m_teselaFaltaba = falta;
        }
    }
}

void Backend::vigilarRecepcion()
{
    // Enlace activo pero sin tramas válidas: cable flojo, radio fuera de
    // alcance, baudrate equivocado o aviónica apagada
    if (!m_flujoActivo || m_avisoSinDatos || !m_tUltimaTrama.isValid())
        return;
    const qint64 ms = m_tUltimaTrama.elapsed();
    if (ms >= kSinDatosMs) {
        m_avisoSinDatos = true;
        publicar(QStringLiteral("Sin datos válidos desde hace %1 s (revisar enlace, baudrate o aviónica).")
                     .arg(ms / 1000),
                 QStringLiteral("danger"));
    }
}

void Backend::onSlowTick()
{
    bool emitir = false;
    vigilarRecepcion();

    if (++m_ticksLentos % 4 == 0) {  // batería del PC cada 2 s
        const int b = leerBateriaPc();
        if (b != m_pcBattery) {
            m_pcBattery = b;
            emitir = true;
        }
    }

    if (m_slowDirty) {
        m_slowDirty = false;
        const Tele::Frame& f = m_ultimo;
        m_hasSlow = true;
        m_etapa = f.etapa().toUpper();
        // Texto de etapa (FSM) -> estilo de la etiqueta
        static const std::pair<const char*, const char*> kEstilos[] = {
            {"ASCENSO", "ascenso"}, {"APOGEO", "apogeo"}, {"DESPLIEGUE", "despliegue"},
            {"DESCENSO", "descenso"}, {"RECUPERACION", "descenso"},
        };
        m_etapaEstilo = QStringLiteral("espera");
        for (const auto& [clave, estilo] : kEstilos) {
            if (m_etapa.contains(QLatin1String(clave))) {
                m_etapaEstilo = QLatin1String(estilo);
                break;
            }
        }
        m_sd = f.edoSd != 0;
        m_mosfet = f.estadoMosfet != 0;
        m_gpsFix = m_ultimoFix;
        m_origenDisparo = f.origenDisparo;
        m_ultimoComando = f.ultimoComando;
        m_vbat = f.vbat;
        m_current = f.current;
        m_bat = f.bat;
        m_temp = f.temp;
        m_altMax = f.altMax;
        m_tMisionLento = f.tMision;
        m_numSatLento = f.numSat;
        emitir = true;
    }

    if (emitir)
        Q_EMIT slowChanged();
}

int Backend::leerBateriaPc()
{
#ifdef Q_OS_LINUX
    const QDir dir(QStringLiteral("/sys/class/power_supply"));
    const QStringList baterias = dir.entryList({QStringLiteral("BAT*")}, QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString& b : baterias) {
        QFile f(dir.filePath(b + QStringLiteral("/capacity")));
        if (f.open(QIODevice::ReadOnly)) {
            bool ok = false;
            const int v = f.readAll().trimmed().toInt(&ok);
            if (ok)
                return v;
        }
    }
#endif
    return -1;
}

// ------------------------------------------------------------------
// Estado del enlace
// ------------------------------------------------------------------
void Backend::onStatus(const QString& message, const QString& category)
{
    // Mensajes del worker. Solo éxito / error / desconexión cambian el estado
    // del enlace; los informativos ("Enviando: ...") no deben alterarlo.
    // "Grabando en" y "Error creando CSV" no hablan del enlace.
    const bool sobreArchivo = message.startsWith(QLatin1String("Grabando en"))
                              || message.startsWith(QLatin1String("Error creando CSV"))
                              || message.startsWith(QLatin1String("Error enviando"))
                              || message.startsWith(QLatin1String("Error: No conectado"));
    if (!sobreArchivo) {
        if (category == QLatin1String("success")) {
            m_connected = true;
            if (!m_flujoActivo) {
                m_flujoActivo = true;
                m_avisoSinDatos = false;
                m_tienePrevio = false;
                m_fixPrevio = -1;
                m_sdPrevio = -1;
                m_tUltimaTrama.start();  // plazo para la primera trama
            }
        } else if (category == QLatin1String("danger") || message.contains(QLatin1String("Desconectado"))) {
            m_connected = false;
            m_flujoActivo = false;
        } else if (message.startsWith(QStringLiteral("Fin de la simulación"))) {
            m_flujoActivo = false;
        }
    }
    publicar(message, category);
}

void Backend::escribirLogConsola(const QString& message, const QString& category)
{
    // Se abre con el primer mensaje de la sesión (incluye el Pre-Flight)
    if (!m_logConsola.isOpen()) {
        QDir().mkpath(Paths::logsDir());
        const QString nombre = QStringLiteral("consola_%1.log")
                                   .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")));
        m_logConsola.setFileName(Paths::logsDir() + QLatin1Char('/') + nombre);
        if (!m_logConsola.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            qWarning() << "No se pudo crear el registro de consola:" << m_logConsola.errorString();
            return;
        }
    }
    const QString cat = category.isEmpty() ? QStringLiteral("INFO") : category.toUpper();
    const QString linea = QStringLiteral("%1 [%2] %3\n")
                              .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")),
                                   cat, message);
    m_logConsola.write(linea.toUtf8());
    m_logConsola.flush();  // pocos mensajes: se garantiza que quede en disco
}

void Backend::publicar(const QString& message, const QString& category)
{
    const QString cat = (category == QLatin1String("success") || category == QLatin1String("danger")
                         || category == QLatin1String("warning"))
                            ? category
                            : QString();
    const QString hora = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    Q_EMIT statusLine(QStringLiteral("[%1]: %2").arg(category.toUpper(), message));
    Q_EMIT consoleEvent(hora, message, cat);
    escribirLogConsola(message, category);

    const bool actualEsAviso = m_statusCategory == QLatin1String("warning")
                               || m_statusCategory == QLatin1String("danger");
    if (cat.isEmpty() && actualEsAviso && m_tAviso.isValid() && m_tAviso.elapsed() < kRetencionAvisoMs) {
        Q_EMIT statusChanged();  // el estado del enlace pudo cambiar
        return;
    }
    if (cat == QLatin1String("warning") || cat == QLatin1String("danger"))
        m_tAviso.start();
    m_statusMessage = message;
    m_statusCategory = cat;
    Q_EMIT statusChanged();
}

void Backend::onPorts(const QStringList& ports)
{
    m_ports = ports;
    Q_EMIT portsChanged();
}

// ------------------------------------------------------------------
// Acciones
// ------------------------------------------------------------------
void Backend::requestConnect(const QString& port, int baud)
{
    if (port.isEmpty() || port == QLatin1String("Ninguno"))
        return;
    publicar(QStringLiteral("Solicitando conexión a %1...").arg(port), QStringLiteral("info"));
    Q_EMIT connectRequested(port, baud);
}

void Backend::requestDisconnect()
{
    Q_EMIT disconnectRequested();
    publicar(QStringLiteral("Solicitando desconexión..."), QStringLiteral("info"));
}

void Backend::sendCommand(const QString& command, const QString& message)
{
    Q_EMIT commandRequested(command);
    publicar(message, QStringLiteral("info"));
}

void Backend::setSavingMode(bool activo)
{
    sendCommand(activo ? QStringLiteral("3\n") : QStringLiteral("4\n"),
                activo ? QStringLiteral("Comando enviado: Modo Ahorro Activado (3)")
                       : QStringLiteral("Comando enviado: Modo Ahorro Desactivado (4)"));
}

void Backend::repeatSimulation()
{
    clearView();
    Q_EMIT repeatSimulationRequested();
    publicar(QStringLiteral("Repitiendo simulación..."), QStringLiteral("info"));
}

void Backend::clearView()
{
    // Borra gráficas, trayectorias y tasas para empezar una sesión limpia
    HubBatch descarte;
    if (m_hub)
        m_hub->take(descarte);
    m_series->clearAll();
    m_track->clear();
    m_altMaxRegistrada = 0;
    m_tienePrevio = false;
    m_fixPrevio = -1;
    m_teselaPrevia = -1;
    Q_EMIT fastChanged();
    Q_EMIT viewCleared();
}

void Backend::launch()
{
    const QVariantMap c = ConfigManager::instance()->data();
    m_configPort = c.value(QStringLiteral("puerto")).toString();
    if (m_configPort.isEmpty())
        m_configPort = QStringLiteral("Ninguno");
    m_configBaud = c.value(QStringLiteral("baudrate"), 115200).toInt();

    if (c.value(QStringLiteral("is_simulation")).toBool()) {
        m_simMode = true;
        const double vel = c.value(QStringLiteral("velocidad_simulacion"), 1.0).toDouble();
        const double inicio = c.value(QStringLiteral("inicio_simulacion"), 0.0).toDouble();
        const QString archivo = Paths::resolverDato(
            c.value(QStringLiteral("archivo_simulacion"), QStringLiteral("telemetria_esfm_ordenada.csv")).toString());
        const QString desde = inicio > 0 ? QStringLiteral(" · desde %1").arg(Tele::formatoTiempo(inicio))
                                         : QString();
        m_simLabel = QStringLiteral("SIM x%1%2").arg(QString::number(vel, 'g'), desde);
        QTimer::singleShot(1500, this, [this, archivo, vel, inicio] {
            Q_EMIT simulationRequested(archivo, vel, inicio);
        });
    } else {
        const QString puerto = m_configPort;
        const int baud = m_configBaud;
        QTimer::singleShot(500, this, [this, puerto, baud] {
            Q_EMIT adoptOrConnectRequested(puerto, baud);
        });
    }
    Q_EMIT launchChanged();
}

void Backend::computeCsvDuration(const QString& path)
{
    // Archivos grandes tardan ~1 s: se leen en el pool de hilos de Qt
    QtConcurrent::run(&Tele::duracionCsv, Paths::resolverDato(path)).then(this, [this, path](double d) {
        Q_EMIT csvDurationReady(path, d);
    });
}

QString Backend::formatTime(double seg) const { return Tele::formatoTiempo(seg); }

void Backend::activateClosingAnimation(QObject* raiz)
{
    if (!raiz)
        return;
    QObject* objetivo = nullptr;
    const auto hijos = raiz->findChildren<QObject*>();
    for (QObject* h : hijos) {
        const QString nombre = h->objectName();
        if (nombre.isEmpty() || !h->property("running").isValid())
            continue;
        h->setProperty("running", false);
        if (nombre.contains(QLatin1String("cierre"), Qt::CaseInsensitive))
            objetivo = h;
    }
    if (objetivo) {
        qInfo().noquote() << "[3D] Iniciando animación:" << objetivo->objectName();
        objetivo->setProperty("running", true);
    } else {
        qInfo() << "[3D] El modelo no trae animación 'Cierre'.";
    }
}
