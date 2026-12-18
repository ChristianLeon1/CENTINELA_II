// AÑO: 2026 CREADOR: Ramírez León Christian Yael
// SUBSISTEMA: Estación Terrena - CENTINELA II

#include "serialworker.h"

#include "paths.h"
#include "telemetryhub.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QSerialPortInfo>
#include <QStringDecoder>
#include <QTimer>

#include <algorithm>

namespace {

constexpr double kPeriodoTasaS = 0.25;  // una muestra de paq/s cada 0.25 s de misión
constexpr qsizetype kMaxRuido = 8192;

bool esUtf8Valido(QByteArrayView v)
{
    for (char c : v) {
        if (uchar(c) >= 0x80) {
            QStringDecoder dec(QStringDecoder::Utf8);
            const QString s = dec.decode(v);
            Q_UNUSED(s);
            return !dec.hasError();
        }
    }
    return true;  // ASCII puro (caso normal)
}

} // namespace

SerialWorker::SerialWorker(TelemetryHub* hub, QObject* parent)
    : QObject(parent)
    , m_hub(hub)
{
    m_clock.start();
}

SerialWorker::~SerialWorker()
{
    closeCsvFile();
}

// ------------------------------------------------------------------
// Inicialización y puertos
// ------------------------------------------------------------------
void SerialWorker::init()
{
    m_port = new QSerialPort(this);
    connect(m_port, &QSerialPort::readyRead, this, &SerialWorker::onReadyRead);
    connect(m_port, &QSerialPort::errorOccurred, this, &SerialWorker::handleSerialError);

    m_simTimer = new QTimer(this);
    m_simTimer->setSingleShot(true);
    m_simTimer->setTimerType(Qt::PreciseTimer);
    connect(m_simTimer, &QTimer::timeout, this, &SerialWorker::simStep);

#ifdef Q_OS_LINUX
    m_portMonitor = new QFileSystemWatcher(this);
    m_portMonitor->addPath(QStringLiteral("/dev"));
    connect(m_portMonitor, &QFileSystemWatcher::directoryChanged, this,
            &SerialWorker::checkAvailablePorts);
#else
    m_portPoll = new QTimer(this);
    connect(m_portPoll, &QTimer::timeout, this, &SerialWorker::checkAvailablePorts);
    m_portPoll->start(2000);
#endif

    checkAvailablePorts();
}

void SerialWorker::checkAvailablePorts()
{
    QStringList nombres;
    const auto puertos = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo& p : puertos)
        if (!p.portName().contains(QLatin1String("ttyS")))
            nombres << p.portName();

    if (nombres == m_knownPorts)
        return;
    m_knownPorts = nombres;
    Q_EMIT portListUpdated(nombres);

    if (m_autoReconnect && nombres.contains(m_targetPort)) {
        Q_EMIT statusUpdate(
            QStringLiteral("Puerto %1 detectado. Reconectando en 1s...").arg(m_targetPort),
            QStringLiteral("warning"));
        QTimer::singleShot(1000, this, &SerialWorker::attemptReconnect);
    }
}

void SerialWorker::attemptReconnect()
{
    if (m_autoReconnect && !m_targetPort.isEmpty())
        startConnection(m_targetPort, m_targetBaud);
}

// ------------------------------------------------------------------
// Conexión
// ------------------------------------------------------------------
void SerialWorker::startConnection(const QString& port, int baud)
{
    if (m_port->isOpen())
        return;
    if (m_simulating) {
        stopSimulation();
        Q_EMIT statusUpdate(QStringLiteral("Simulación detenida para conectar."),
                            QStringLiteral("info"));
    }

    m_targetPort = port;
    m_targetBaud = baud;
    m_port->setPortName(port);
    m_port->setBaudRate(baud);

    if (m_port->open(QIODevice::ReadWrite)) {
        m_port->clear(QSerialPort::AllDirections);
        m_buffer.clear();
        if (m_autoReconnect) {
            Q_EMIT statusUpdate(QStringLiteral("Reconectado a %1. Continuando vuelo...").arg(port),
                                QStringLiteral("success"));
            m_autoReconnect = false;
        } else {
            Q_EMIT statusUpdate(QStringLiteral("Conectado a %1").arg(port),
                                QStringLiteral("success"));
            resetSession();
            openCsvFile();
        }
    } else {
        Q_EMIT statusUpdate(
            QStringLiteral("Error al abrir %1: %2").arg(port, m_port->errorString()),
            QStringLiteral("danger"));
    }
}

void SerialWorker::adoptOrConnect(const QString& port, int baud)
{
    if (m_port->isOpen()) {
        Q_EMIT statusUpdate(QStringLiteral("Enlazado a %1 desde Pre-Flight").arg(m_port->portName()),
                            QStringLiteral("success"));
        return;
    }
    if (!port.isEmpty() && port != QLatin1String("Ninguno"))
        startConnection(port, baud);
}

void SerialWorker::stopConnection()
{
    if (m_simulating) {
        stopSimulation();
        Q_EMIT statusUpdate(QStringLiteral("Desconectado: simulación detenida."),
                            QStringLiteral("info"));
    }
    m_autoReconnect = false;

    if (m_port && m_port->isOpen()) {
        m_port->close();
        Q_EMIT statusUpdate(QStringLiteral("Desconectado manualmente."), QStringLiteral("info"));
    }
    closeCsvFile();
}

void SerialWorker::sendCommand(const QString& command)
{
    if (!m_port || !m_port->isOpen()) {
        Q_EMIT statusUpdate(QStringLiteral("Error: No conectado."), QStringLiteral("danger"));
        return;
    }
    Q_EMIT statusUpdate(QStringLiteral("Enviando: %1").arg(command.trimmed()),
                        QStringLiteral("info"));
    if (m_port->write(command.toUtf8()) < 0)
        Q_EMIT statusUpdate(QStringLiteral("Error enviando: %1").arg(m_port->errorString()),
                            QStringLiteral("danger"));
}

void SerialWorker::handleSerialError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError)
        return;

    if (error == QSerialPort::ResourceError) {
        Q_EMIT statusUpdate(
            QStringLiteral("Cable desconectado. Esperando %1...").arg(m_targetPort),
            QStringLiteral("danger"));
        if (m_port->isOpen())
            m_port->close();
        m_autoReconnect = true;
    } else {
        Q_EMIT statusUpdate(QStringLiteral("Error de Puerto: %1").arg(m_port->errorString()),
                            QStringLiteral("danger"));
    }
}

void SerialWorker::onReadyRead()
{
    m_buffer += m_port->readAll();

    qsizetype inicio = 0;
    for (;;) {
        const qsizetype nl = m_buffer.indexOf('\n', inicio);
        if (nl < 0)
            break;
        handleLine(QByteArrayView(m_buffer.constData() + inicio, nl - inicio));
        inicio = nl + 1;
    }
    m_buffer.remove(0, inicio);

    // Solo se purga el resto SIN salto de línea: un bloque grande de tramas
    // completas ya no se descarta por error.
    if (m_buffer.size() > kMaxRuido) {
        m_buffer.clear();
        Q_EMIT statusUpdate(QStringLiteral("Buffer serial purgado por exceso de ruido."),
                            QStringLiteral("warning"));
    }
}

void SerialWorker::handleLine(QByteArrayView line)
{
    if (!esUtf8Valido(line))
        return;
    const QByteArrayView limpia = line.trimmed();
    if (limpia.isEmpty())
        return;

    QList<QByteArray> partes;
    qsizetype desde = 0;
    for (;;) {
        const qsizetype coma = limpia.indexOf(',', desde);
        const qsizetype fin = coma < 0 ? limpia.size() : coma;
        partes.append(limpia.sliced(desde, fin - desde).trimmed().toByteArray());
        if (coma < 0)
            break;
        desde = coma + 1;
    }
    processPacket(partes);
}

// ------------------------------------------------------------------
// Simulación desde CSV
// ------------------------------------------------------------------
void SerialWorker::runSimulation(const QString& path, double speed, double start)
{
    // Reproduce un CSV respetando el tiempo de misión (última columna). No
    // bloquea el hilo: cada paquete se agenda con un QTimer, así se siguen
    // atendiendo Conectar / Desconectar / comandos durante la simulación.
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        Q_EMIT statusUpdate(QStringLiteral("Archivo no encontrado: %1").arg(path),
                            QStringLiteral("danger"));
        return;
    }

    stopSimulation();
    m_autoReconnect = false;  // nunca mezclar datos en vivo con la simulación
    if (m_port->isOpen()) {
        m_port->close();
        closeCsvFile();
        Q_EMIT statusUpdate(QStringLiteral("Puerto serial cerrado para simular."),
                            QStringLiteral("info"));
    }

    m_simFile.setFileName(path);
    if (!m_simFile.open(QIODevice::ReadOnly)) {
        Q_EMIT statusUpdate(QStringLiteral("Error en simulación: %1").arg(m_simFile.errorString()),
                            QStringLiteral("danger"));
        return;
    }
    m_simPath = path;
    m_simSpeed = speed > 0 ? speed : 1.0;
    m_simStart = start;
    m_simulating = true;
    resetSession();

    m_simT0Data.reset();
    m_simLastT.reset();
    m_simPending.reset();

    // "Adelantar" como en un video: descarta las tramas anteriores al punto
    // de inicio sin procesarlas
    if (start > 0) {
        Tele::RelojCSV reloj;
        while (auto sig = simRead()) {
            if (reloj.avanzar(sig->t) >= start) {
                m_simPending = std::move(sig);
                break;
            }
        }
    }
    m_simInicioReal = now();
    Q_EMIT statusUpdate(QStringLiteral("Iniciando simulación: %1 · velocidad x%2 · desde %3")
                            .arg(QFileInfo(path).fileName(), QString::number(m_simSpeed, 'g'),
                                 Tele::formatoTiempo(start)),
                        QStringLiteral("success"));
    m_simTimer->start(0);
}

std::optional<SerialWorker::SimPaquete> SerialWorker::simRead()
{
    SimPaquete p;
    while (!m_simFile.atEnd()) {
        const QByteArray linea = m_simFile.readLine();
        if (Tele::extraerTramaCsv(linea, p.partes)) {
            p.t = Tele::tiempoTrama(p.partes);
            return p;
        }
    }
    return std::nullopt;
}

void SerialWorker::simStep()
{
    if (!m_simulating || !m_simFile.isOpen())
        return;

    // Envía todos los paquetes cuyo instante ya llegó (máx. 200 por paso
    // para devolver el control al bucle de eventos)
    for (int i = 0; i < 200; ++i) {
        if (!m_simPending) {
            m_simPending = simRead();
            if (!m_simPending) {
                Q_EMIT statusUpdate(QStringLiteral("Fin de la simulación · velocidad x%1 · duración real %2 · t. misión final %3 s")
                                        .arg(QString::number(m_simSpeed, 'g'),
                                             Tele::formatoTiempo(now() - m_simInicioReal),
                                             m_simLastT ? QString::number(*m_simLastT, 'f', 2) : QStringLiteral("--")),
                                    QStringLiteral("info"));
                stopSimulation();
                return;
            }
        }

        const std::optional<double> t = m_simPending->t;
        int esperaMs = 16;  // sin tiempo en la trama: ~60 paquetes/s
        if (t) {
            // Re-anclar al inicio o si el tiempo retrocede
            if (!m_simT0Data || (m_simLastT && *t < *m_simLastT)) {
                m_simT0Data = *t;
                m_simT0Wall = now();
            }
            const double objetivo = m_simT0Wall + (*t - *m_simT0Data) / m_simSpeed;
            esperaMs = int((objetivo - now()) * 1000.0);
            if (esperaMs > 0) {
                m_simTimer->start(esperaMs);
                return;
            }
        }

        const QList<QByteArray> partes = std::move(m_simPending->partes);
        m_simPending.reset();
        if (t)
            m_simLastT = t;
        processPacket(partes);
        if (!t) {
            m_simTimer->start(esperaMs);
            return;
        }
    }
    m_simTimer->start(0);
}

void SerialWorker::repeatSimulation()
{
    if (!m_simPath.isEmpty())
        runSimulation(m_simPath, m_simSpeed, m_simStart);
    else
        Q_EMIT statusUpdate(QStringLiteral("No hay simulación para repetir."),
                            QStringLiteral("warning"));
}

void SerialWorker::stopSimulation()
{
    m_simulating = false;
    if (m_simTimer)
        m_simTimer->stop();
    if (m_simFile.isOpen())
        m_simFile.close();
    m_simPending.reset();
}

// ------------------------------------------------------------------
// Procesamiento de paquetes
// ------------------------------------------------------------------
void SerialWorker::warnThrottled(const QString& msg)
{
    // Una línea ruidosa puede producir cientos de avisos por segundo: se
    // limita a 5/s para no saturar la cola de eventos de la interfaz. El
    // último aviso suprimido se publica al vencer el intervalo, así nunca se
    // pierde el error más reciente.
    const double t = now();
    if (m_tUltimoAviso >= 0 && t - m_tUltimoAviso < 0.2) {
        ++m_avisosSuprimidos;
        m_ultimoSuprimido = msg;
        if (!m_avisoAgendado) {
            m_avisoAgendado = true;
            const int ms = std::max(1, int((m_tUltimoAviso + 0.2 - t) * 1000.0) + 1);
            QTimer::singleShot(ms, this, &SerialWorker::flushAvisos);
        }
        return;
    }
    m_tUltimoAviso = t;
    Q_EMIT statusUpdate(msg, QStringLiteral("warning"));
}

void SerialWorker::flushAvisos()
{
    m_avisoAgendado = false;
    if (m_avisosSuprimidos == 0)
        return;
    QString texto = m_ultimoSuprimido;
    if (m_avisosSuprimidos > 1)
        texto += QStringLiteral(" (+%1 avisos más)").arg(m_avisosSuprimidos - 1);
    m_avisosSuprimidos = 0;
    m_ultimoSuprimido.clear();
    m_tUltimoAviso = now();
    Q_EMIT statusUpdate(texto, QStringLiteral("warning"));
}

void SerialWorker::processPacket(const QList<QByteArray>& partes)
{
    Packet pkt;
    const QByteArray unida = partes.join(',');
    pkt.line = RawLine{QDateTime::currentMSecsSinceEpoch(), QString::fromUtf8(unida)};

    Tele::ErrorTrama err;
    const Tele::Parse r = Tele::parseTrama(partes, pkt.frame, &err);
    if (r != Tele::Parse::Ok) {
        m_hub->publish(std::move(pkt));  // el monitor serial muestra la línea igual
        if (r == Tele::Parse::ErrorCampo)
            warnThrottled(err.mensaje());
        else
            warnThrottled(QStringLiteral("Longitud de paquete incorrecta: %1 campos (se esperan 25 o 28)")
                              .arg(partes.size()));
        return;
    }

    const Tele::Frame& f = pkt.frame;
    ++m_packetCount;
    const double velZ = m_velZ.update(f.tMision, f.altRel);
    const Tele::IntegradorVelocidad::Vel v3 = m_velAcc.update(f, velZ);

    // Registro en CSV oficial de salida (mismo formato que la versión Python)
    if (m_csv.isOpen()) {
        QByteArray fila = QByteArray::number(m_packetCount);
        fila += ',';
        fila += unida;
        fila += ',';
        fila += QByteArray::number(velZ, 'f', 3);
        fila += "\r\n";
        m_csv.write(fila);
        if (m_packetCount % 100 == 0)
            m_csv.flush();
    }

    pkt.valid = true;
    pkt.velZ = velZ;
    pkt.fix = Tele::gpsFixValido(f.numSat, f.lat, f.lon);
    pkt.recibidos = m_packetCount;
    pkt.perdidos = m_lostPackets;
    pkt.sample = {f.tMision, f.presion, f.temp, f.vbat, f.current, f.altRel, velZ,
                  v3.x, v3.y, v3.z, v3.mag};

    // Tasa de recepción (paquetes/s de tiempo de misión)
    if (const auto tasa = m_tasa.update(f.tMision, m_packetCount)) {
        const double t = f.tMision;
        const bool dentro = m_tUltimaTasa && *m_tUltimaTasa <= t && t < *m_tUltimaTasa + kPeriodoTasaS;
        if (!dentro) {
            m_tUltimaTasa = t;
            pkt.rate = RateSample{t, *tasa};
        }
    }

    m_hub->publish(std::move(pkt));
}

void SerialWorker::resetSession()
{
    m_lostPackets = 0;
    m_packetCount = 0;
    m_velZ.reset();
    m_velAcc.reset();
    m_tasa.reset();
    m_tUltimaTasa.reset();
}

// ------------------------------------------------------------------
// Registro CSV
// ------------------------------------------------------------------
void SerialWorker::openCsvFile()
{
    closeCsvFile();
    const QString nombre = QStringLiteral("log_vuelo_%1.csv")
                               .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")));
    QDir().mkpath(Paths::logsDir());
    m_csv.setFileName(Paths::logsDir() + QLatin1Char('/') + nombre);
    if (!m_csv.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        Q_EMIT statusUpdate(QStringLiteral("Error creando CSV: %1").arg(m_csv.errorString()),
                            QStringLiteral("danger"));
        return;
    }
    m_csv.write(Tele::csvHeader().join(',') + "\r\n");
    Q_EMIT statusUpdate(QStringLiteral("Grabando en: logs/%1").arg(nombre), QStringLiteral("success"));
}

void SerialWorker::closeCsvFile()
{
    if (m_csv.isOpen()) {
        m_csv.flush();
        m_csv.close();
    }
}
