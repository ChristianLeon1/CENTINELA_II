// AÑO: 2026 CREADOR: Ramírez León Christian Yael
// SUBSISTEMA: Estación Terrena - CENTINELA II
//
// Hilo de comunicaciones: conexión serial, reproducción de CSV, parseo y
// registro. Vive en su propio QThread (sin GIL: es concurrencia real).
//
// - Reconexión automática ante desconexiones físicas (ResourceError).
// - Parseo adaptable de telemetría (25 o 28 columnas) y filtro de ttyS.
// - Los datos van al TelemetryHub; por señales solo viajan mensajes de
//   estado y la lista de puertos (eventos poco frecuentes).

#pragma once

#include "telemetria.h"

#include <QByteArray>
#include <QElapsedTimer>
#include <QFile>
#include <QList>
#include <QObject>
#include <QSerialPort>
#include <QStringList>

#include <optional>

class QFileSystemWatcher;
class QTimer;
class TelemetryHub;

class SerialWorker : public QObject
{
    Q_OBJECT

public:
    explicit SerialWorker(TelemetryHub* hub, QObject* parent = nullptr);
    ~SerialWorker() override;

public Q_SLOTS:
    void init();  // se invoca ya dentro del hilo del worker
    void checkAvailablePorts();
    void startConnection(const QString& port, int baud);
    // Si el Pre-Flight ya dejó el puerto abierto lo adopta; si no, conecta.
    void adoptOrConnect(const QString& port, int baud);
    void stopConnection();
    void sendCommand(const QString& command);
    void runSimulation(const QString& path, double speed, double start);
    void repeatSimulation();

Q_SIGNALS:
    void portListUpdated(const QStringList& ports);
    void statusUpdate(const QString& message, const QString& category);

private Q_SLOTS:
    void onReadyRead();
    void handleSerialError(QSerialPort::SerialPortError error);
    void attemptReconnect();
    void simStep();

private:
    struct SimPaquete
    {
        QList<QByteArray> partes;
        std::optional<double> t;
    };

    void handleLine(QByteArrayView line);
    void processPacket(const QList<QByteArray>& partes);
    void resetSession();
    void openCsvFile();
    void closeCsvFile();
    void stopSimulation();
    std::optional<SimPaquete> simRead();
    double now() const { return double(m_clock.nsecsElapsed()) * 1e-9; }
    void warnThrottled(const QString& msg);

    TelemetryHub* m_hub;
    QSerialPort* m_port = nullptr;
    QFileSystemWatcher* m_portMonitor = nullptr;
    QTimer* m_portPoll = nullptr;
    QStringList m_knownPorts;
    QByteArray m_buffer;

    // --- Reconexión automática ---
    QString m_targetPort;
    int m_targetBaud = 115200;
    bool m_autoReconnect = false;

    // --- Simulación ---
    QTimer* m_simTimer = nullptr;
    QFile m_simFile;
    QString m_simPath;
    double m_simSpeed = 1.0;
    double m_simStart = 0.0;
    bool m_simulating = false;
    std::optional<SimPaquete> m_simPending;
    std::optional<double> m_simT0Data;
    double m_simT0Wall = 0.0;
    double m_simInicioReal = 0.0;    // reloj al iniciar (duración real)
    std::optional<double> m_simLastT;

    // --- Sesión ---
    qint64 m_packetCount = 0;
    qint64 m_lostPackets = 0;
    Tele::EstimadorVelocidad m_velZ{1.0};
    Tele::EstimadorTasa m_tasa{1.0};
    Tele::IntegradorVelocidad m_velAcc;
    std::optional<double> m_tUltimaTasa;

    // --- Registro CSV ---
    QFile m_csv;

    QElapsedTimer m_clock;
    double m_tUltimoAviso = -1.0;
    int m_avisosSuprimidos = 0;
    QString m_ultimoSuprimido;       // se publica al vencer el intervalo
    bool m_avisoAgendado = false;
    void flushAvisos();
};
