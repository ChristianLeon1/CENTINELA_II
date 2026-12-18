// AÑO: 2026 CREADOR: Christian Yael Ramírez León
//
// Puente entre la interfaz QML y el hilo de comunicaciones.
//
// Flujo de datos:
//     SerialWorker (hilo propio) --publish--> TelemetryHub (mutex)
//     Backend (hilo GUI), reloj de cuadro (60 Hz por defecto):
//         take() -> series de gráficas, traza GPS, monitor serial y
//         propiedades "rápidas" (3D, altímetro, cinemática, GPS)
//     Reloj lento (2 Hz): estados, baterías y detalle de telemetría.
// Las propiedades se agrupan en dos señales (fastChanged / slowChanged)
// para que los bindings se re-evalúen como mucho una vez por cuadro.

#pragma once

#include "seriallogmodel.h"
#include "seriesstore.h"
#include "telemetryhub.h"
#include "trackstore.h"

#include <QElapsedTimer>
#include <QFile>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;
class SerialWorker;

class Backend : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // --- Rápidas (cada cuadro con datos nuevos) ---
    Q_PROPERTY(bool hasData MEMBER m_hasData NOTIFY fastChanged)
    Q_PROPERTY(double q0 MEMBER m_q0 NOTIFY fastChanged)
    Q_PROPERTY(double q1 MEMBER m_q1 NOTIFY fastChanged)
    Q_PROPERTY(double q2 MEMBER m_q2 NOTIFY fastChanged)
    Q_PROPERTY(double q3 MEMBER m_q3 NOTIFY fastChanged)
    Q_PROPERTY(double altRel MEMBER m_altRel NOTIFY fastChanged)
    Q_PROPERTY(int altDecimales MEMBER m_altDecimales NOTIFY fastChanged)
    Q_PROPERTY(double altMaxRegistrada MEMBER m_altMaxRegistrada NOTIFY fastChanged)
    Q_PROPERTY(QString horaGps MEMBER m_horaGps NOTIFY fastChanged)
    Q_PROPERTY(double altGps MEMBER m_altGps NOTIFY fastChanged)
    Q_PROPERTY(double velZ MEMBER m_velZ NOTIFY fastChanged)
    Q_PROPERTY(double ax MEMBER m_ax NOTIFY fastChanged)
    Q_PROPERTY(double ay MEMBER m_ay NOTIFY fastChanged)
    Q_PROPERTY(double az MEMBER m_az NOTIFY fastChanged)
    Q_PROPERTY(double yaw MEMBER m_yaw NOTIFY fastChanged)
    Q_PROPERTY(double tMision MEMBER m_tMision NOTIFY fastChanged)
    Q_PROPERTY(double lat MEMBER m_lat NOTIFY fastChanged)
    Q_PROPERTY(double lon MEMBER m_lon NOTIFY fastChanged)
    Q_PROPERTY(int numSat MEMBER m_numSat NOTIFY fastChanged)
    Q_PROPERTY(bool fix MEMBER m_fix NOTIFY fastChanged)
    Q_PROPERTY(int recibidos MEMBER m_recibidos NOTIFY fastChanged)
    Q_PROPERTY(int perdidos MEMBER m_perdidos NOTIFY fastChanged)

    // --- Lentas (2 Hz) ---
    Q_PROPERTY(bool hasSlowData MEMBER m_hasSlow NOTIFY slowChanged)
    Q_PROPERTY(QString etapa MEMBER m_etapa NOTIFY slowChanged)
    Q_PROPERTY(QString etapaEstilo MEMBER m_etapaEstilo NOTIFY slowChanged)
    Q_PROPERTY(bool sd MEMBER m_sd NOTIFY slowChanged)
    Q_PROPERTY(bool mosfet MEMBER m_mosfet NOTIFY slowChanged)
    Q_PROPERTY(bool gpsFix MEMBER m_gpsFix NOTIFY slowChanged)
    Q_PROPERTY(QString origenDisparo MEMBER m_origenDisparo NOTIFY slowChanged)
    Q_PROPERTY(QString ultimoComando MEMBER m_ultimoComando NOTIFY slowChanged)
    Q_PROPERTY(double vbat MEMBER m_vbat NOTIFY slowChanged)
    Q_PROPERTY(double current MEMBER m_current NOTIFY slowChanged)
    Q_PROPERTY(int bat MEMBER m_bat NOTIFY slowChanged)
    Q_PROPERTY(double temp MEMBER m_temp NOTIFY slowChanged)
    Q_PROPERTY(double altMax MEMBER m_altMax NOTIFY slowChanged)
    Q_PROPERTY(double tMisionLento MEMBER m_tMisionLento NOTIFY slowChanged)
    Q_PROPERTY(int numSatLento MEMBER m_numSatLento NOTIFY slowChanged)
    Q_PROPERTY(int pcBattery MEMBER m_pcBattery NOTIFY slowChanged)  // -1 = N/A

    // --- Enlace y estado ---
    Q_PROPERTY(QStringList ports READ ports NOTIFY portsChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusChanged)
    Q_PROPERTY(QString statusCategory READ statusCategory NOTIFY statusChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY statusChanged)
    Q_PROPERTY(QString configPort READ configPort NOTIFY launchChanged)
    Q_PROPERTY(int configBaud READ configBaud NOTIFY launchChanged)
    Q_PROPERTY(bool simulationMode READ simulationMode NOTIFY launchChanged)
    Q_PROPERTY(QString simLabel READ simLabel NOTIFY launchChanged)
    Q_PROPERTY(QString gpuInfo READ gpuInfo NOTIFY gpuInfoChanged)

    // --- Datos compartidos ---
    Q_PROPERTY(SeriesStore* series READ series CONSTANT)
    Q_PROPERTY(TrackStore* track READ track CONSTANT)
    Q_PROPERTY(SerialLogModel* serialLog READ serialLog CONSTANT)

    // --- Recursos ---
    Q_PROPERTY(QUrl modelUrl READ modelUrl CONSTANT)
    Q_PROPERTY(QUrl hdrUrl READ hdrUrl CONSTANT)
    Q_PROPERTY(QString mapsUrl READ mapsUrl CONSTANT)
    Q_PROPERTY(bool logoAvailable READ logoAvailable CONSTANT)
    Q_PROPERTY(QUrl baseDirUrl READ baseDirUrl CONSTANT)
    Q_PROPERTY(int minSatFix READ minSatFix CONSTANT)

public:
    static Backend* instance();
    static Backend* create(QQmlEngine*, QJSEngine*);

    // Se llama una vez desde main(), antes de cargar el QML
    void attach(TelemetryHub* hub, SerialWorker* worker);

    QStringList ports() const { return m_ports; }
    QString statusMessage() const { return m_statusMessage; }
    QString statusCategory() const { return m_statusCategory; }
    bool connected() const { return m_connected; }
    QString configPort() const { return m_configPort; }
    int configBaud() const { return m_configBaud; }
    bool simulationMode() const { return m_simMode; }
    QString simLabel() const { return m_simLabel; }
    QString gpuInfo() const { return m_gpuInfo; }
    void setGpuInfo(const QString& s);

    SeriesStore* series() const { return m_series; }
    TrackStore* track() const { return m_track; }
    SerialLogModel* serialLog() const { return m_log; }

    QUrl modelUrl() const;
    QUrl hdrUrl() const;
    QString mapsUrl() const;
    bool logoAvailable() const;
    QUrl baseDirUrl() const;
    int minSatFix() const;

    // --- Acciones desde QML ---
    Q_INVOKABLE void requestConnect(const QString& port, int baud);
    Q_INVOKABLE void requestDisconnect();
    Q_INVOKABLE void sendCommand(const QString& command, const QString& message);
    Q_INVOKABLE void setSavingMode(bool activo);
    Q_INVOKABLE void repeatSimulation();
    Q_INVOKABLE void clearView();
    Q_INVOKABLE void launch();  // tras "ESTABLECER CONFIGURACIÓN Y LANZAR"
    Q_INVOKABLE void computeCsvDuration(const QString& path);
    Q_INVOKABLE QString formatTime(double seg) const;
    Q_INVOKABLE QString urlToLocalFile(const QUrl& url) const { return url.toLocalFile(); }
    Q_INVOKABLE void activateClosingAnimation(QObject* raiz);

Q_SIGNALS:
    void fastChanged();
    void slowChanged();
    void portsChanged();
    void statusChanged();
    void launchChanged();
    void gpuInfoChanged();
    void statusLine(const QString& line);        // monitor del Pre-Flight
    // Cada mensaje de la consola (historial de la barra inferior)
    void consoleEvent(const QString& hora, const QString& message, const QString& category);
    void csvDurationReady(const QString& path, double duration);
    void viewCleared();

    // Hacia el worker (conexión en cola: cruzan de hilo)
    void connectRequested(const QString& port, int baud);
    void adoptOrConnectRequested(const QString& port, int baud);
    void disconnectRequested();
    void commandRequested(const QString& command);
    void simulationRequested(const QString& path, double speed, double start);
    void repeatSimulationRequested();

private:
    explicit Backend(QObject* parent = nullptr);
    void onFrameTick();
    void onSlowTick();
    void onStatus(const QString& message, const QString& category);
    // Publica en la consola. Un mensaje informativo no tapa un aviso o error
    // de hace menos de kRetencionAvisoMs (sigue quedando en el historial).
    void publicar(const QString& message, const QString& category);
    // Vigilancia de la misión: sin datos, fix GPS, mapa, SD, batería, reinicios
    void vigilarTrama(const Tele::Frame& f, bool fix);
    void vigilarRecepcion();
    static constexpr qint64 kRetencionAvisoMs = 5000;
    static constexpr qint64 kSinDatosMs = 3000;
    static constexpr int kZoomMapa = 18;  // mismo zoom que GpsMap.qml
    void onPorts(const QStringList& ports);
    static int leerBateriaPc();

    TelemetryHub* m_hub = nullptr;
    HubBatch m_batch;
    SeriesStore* m_series;
    TrackStore* m_track;
    SerialLogModel* m_log;
    QTimer m_frameTimer;
    QTimer m_slowTimer;
    int m_ticksLentos = 0;

    // Rápidas
    bool m_hasData = false;
    double m_q0 = 1, m_q1 = 0, m_q2 = 0, m_q3 = 0;
    double m_altRel = 0, m_altGps = 0, m_velZ = 0;
    int m_altDecimales = 0;
    double m_altMaxRegistrada = 0;  // máximo de alt_rel desde la última limpieza (>= 0)
    QString m_horaGps;
    double m_ax = 0, m_ay = 0, m_az = 0, m_yaw = 0, m_tMision = 0;
    double m_lat = 0, m_lon = 0;
    int m_numSat = 0;
    bool m_fix = false;
    int m_recibidos = 0, m_perdidos = 0;

    // Lentas
    bool m_slowDirty = false;
    bool m_hasSlow = false;
    Tele::Frame m_ultimo;
    bool m_ultimoFix = false;
    QString m_etapa = QStringLiteral("RAMPA / ESPERA");
    QString m_etapaEstilo = QStringLiteral("espera");
    bool m_sd = false, m_mosfet = false, m_gpsFix = false;
    QString m_origenDisparo = QStringLiteral("N/A");
    QString m_ultimoComando;
    double m_vbat = 0, m_current = 0, m_temp = 0, m_altMax = 0, m_tMisionLento = 0;
    int m_bat = -1, m_numSatLento = 0;
    int m_pcBattery = -1;

    // Enlace
    QStringList m_ports;
    QString m_statusMessage = QStringLiteral("Esperando...");
    QString m_statusCategory;
    bool m_connected = false;
    QString m_configPort = QStringLiteral("Ninguno");
    int m_configBaud = 115200;
    bool m_simMode = false;
    QString m_simLabel;
    QString m_gpuInfo;
    QElapsedTimer m_tAviso;       // desde el último aviso / error mostrado
    // Registro persistente de la consola: logs/consola_AAAAMMDD_HHMMSS.log
    QFile m_logConsola;
    void escribirLogConsola(const QString& message, const QString& category);

    // Vigilancia
    bool m_flujoActivo = false;   // conectado o simulando
    QElapsedTimer m_tUltimaTrama;
    bool m_avisoSinDatos = false;
    bool m_tienePrevio = false;
    double m_tMisionPrevio = 0;
    int m_fixPrevio = -1;         // -1 desconocido
    int m_sdPrevio = -1;
    bool m_avisoBateria = false;
    qint64 m_teselaPrevia = -1;
    bool m_teselaFaltaba = false;
};
