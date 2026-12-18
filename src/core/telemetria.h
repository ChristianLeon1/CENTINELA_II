// AÑO: 2026 CREADOR: Ramírez León Christian Yael
//
// Definición de la trama de telemetría: esquemas de columnas (25 / 28),
// parseo y utilidades de cinemática. No depende de la interfaz; se ejecuta
// en el hilo del worker serial.

#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

#include <deque>
#include <optional>
#include <utility>

namespace Tele {

// Criterio de fix GPS: la trayectoria (mapa y 3D) solo se traza a partir de
// este número de satélites y con coordenadas distintas de (0, 0).
constexpr int MIN_SAT_FIX = 5;

// Atmósfera estándar internacional (ISA, troposfera)
constexpr double P0_HPA = 1013.25;

// Encabezado oficial de salida para los logs de la GS (idéntico al de Python)
const QList<QByteArray>& csvHeader();

struct Frame
{
    double q1 = 0, q2 = 0, q3 = 0, q0 = 1;
    double ax = 0, ay = 0, az = 0;
    double altAmsl = 0, altRel = 0, altMax = 0;
    int altRelDecimales = 0;  // resolución con la que llegó alt_rel en la trama
    double temp = 0;
    int numSat = 0;
    double lat = 0, lon = 0;
    double altGps = 0;
    int horaH = 0, horaM = 0, horaS = 0;
    double compass = 0;
    QString ultimoComando;
    int fase = 0;
    QString origenDisparo;
    int edoSd = 1;          // la trama de 25 columnas no lo trae
    int estadoMosfet = 0;   // idem
    double vbat = 0, current = 0;
    int bat = 0;
    double tMision = 0;
    double presion = 0;     // reconstruida desde la altitud barométrica

    QString horaGps() const;
    QString etapa() const;
};

enum class Parse { Ok, ColumnasInvalidas, ErrorCampo };

struct ErrorTrama
{
    QString campo;
    int idx = -1;
    QString mensaje() const;
};

// Convierte los campos de una trama. ColumnasInvalidas si el número de
// columnas no corresponde a ningún esquema; ErrorCampo si un campo no se
// pudo convertir (err indica cuál).
Parse parseTrama(const QList<QByteArray>& partes, Frame& out, ErrorTrama* err = nullptr);

// Detecta el formato de una línea de CSV (log de GS o trama cruda) y deja en
// `partes` solo los campos de la trama de aviónica.
bool extraerTramaCsv(const QByteArray& linea, QList<QByteArray>& partes);

// Tiempo de misión (última columna) si se puede convertir.
std::optional<double> tiempoTrama(const QList<QByteArray>& partes);

bool gpsFixValido(int numSat, double lat, double lon);
double presionDesdeAltitud(double altM);
QString etapaNombre(int fase);
QString formatoTiempo(double seg);              // 123.4 -> "02:03.4"
double duracionCsv(const QString& ruta);        // -1 si no se pudo leer

// Velocidad vertical por regresión lineal (mínimos cuadrados) de la altitud
// relativa sobre una ventana temporal. Usa todas las muestras de la ventana:
// reduce el ruido del barómetro y tolera dt irregular.
class EstimadorVelocidad
{
public:
    explicit EstimadorVelocidad(double ventanaS = 1.0) : m_ventana(ventanaS) {}
    void reset();
    double update(double t, double h);
    double valor() const { return m_valor; }

private:
    double m_ventana;
    std::deque<std::pair<double, double>> m_win;
    double m_valor = 0.0;
};

// Paquetes por segundo (tiempo de misión) a partir del contador acumulado.
class EstimadorTasa
{
public:
    explicit EstimadorTasa(double ventanaS = 1.0) : m_ventana(ventanaS) {}
    void reset() { m_win.clear(); }
    std::optional<double> update(double t, qint64 conteo);

private:
    double m_ventana;
    std::deque<std::pair<double, qint64>> m_win;
};

// Velocidad en los 3 ejes integrando las aceleraciones.
//
// 1. La aceleración del sensor se rota al marco del mundo con el cuaternión
//    de la trama (q0 escalar).
// 2. Se le resta un sesgo en el marco del mundo. Ese sesgo arranca en
//    (0, 0, g) si la primera muestra trae gravedad (|a| > g/2) o en 0 si la
//    aceleración ya es lineal (p. ej. BNO08x), y se re-estima en cada reposo:
//    así sirve para ambos tipos de sensor y absorbe el error de calibración.
// 3. Integración por trapecio.
//
// Contra la deriva:
//   - Reposo (ZUPT): con la aceleración quieta (desviación de |a| baja en
//     1 s, media igual a la de reposo) Y la velocidad barométrica ~0, la
//     velocidad se fija en 0. El barómetro evita confundir el reposo con un
//     descenso a velocidad constante bajo paracaídas (también a ≈ 0).
//   - En RAMPA / ESPERA (fase 0) basta con la aceleración quieta (sin exigir
//     el barómetro); nunca sin ella, porque la etapa cambia con retraso.
//   - Eje Z: filtro complementario con la velocidad barométrica
//     (constante kTauBaro): la aceleración da la respuesta rápida y el
//     barómetro corrige la deriva lenta.
//   - Plano horizontal: el cuaternión de una IMU sin magnetómetro no apunta
//     al norte, así que X/Y no se pueden comparar con el GPS componente a
//     componente. Se corrige la RAPIDEZ horizontal hacia la velocidad sobre
//     el suelo del GPS (con >= kMinSatVel satélites), conservando la
//     dirección que da la integración (constante kTauGps).
//   - Tiempo que retrocede (reinicio de aviónica): reinicio a 0; huecos de
//     más de kMaxDt no se integran.
class IntegradorVelocidad
{
public:
    static constexpr double kGravedad = 9.80665;
    static constexpr double kMaxDt = 1.0;
    static constexpr double kVentanaQuietoS = 1.0;
    static constexpr double kSdQuieto = 0.15;      // m/s², desviación de |a|
    static constexpr double kToleranciaQuieto = 0.6; // m/s², |a| medio vs. reposo
    static constexpr double kVelBaroQuieto = 0.5;  // m/s
    static constexpr double kTauSesgo = 2.0;       // s
    static constexpr double kTauBaro = 2.0;        // s
    static constexpr double kTauGps = 3.0;         // s
    static constexpr int kMinSatVel = 4;           // fix 3D mínimo
    static constexpr double kVigenciaGps = 3.0;    // s de misión

    struct Vel
    {
        double x = 0, y = 0, z = 0, mag = 0;
        bool quieto = false;
    };

    void reset();
    // velZBaro: velocidad vertical barométrica (Tele::EstimadorVelocidad)
    Vel update(const Frame& f, double velZBaro);

private:
    bool m_previo = false;
    bool m_sesgoIni = false;
    double m_t = 0;
    double m_sesgo[3] = {0, 0, 0};  // aceleración del mundo en reposo
    double m_a[3] = {0, 0, 0};      // aceleración lineal anterior
    std::deque<std::pair<double, double>> m_win;  // (t, |a|)
    double m_sum = 0, m_sum2 = 0;
    Vel m_v;

    // Velocidad sobre el suelo a partir de posiciones GPS consecutivas
    void actualizarGps(const Frame& f);
    bool m_gpsPrevio = false;
    double m_gpsLat = 0, m_gpsLon = 0, m_gpsSeg = 0;
    double m_velGps = 0;
    double m_tVelGps = -1e9;   // t. misión de la última medición
};

// Tiempo transcurrido acumulado de un CSV. Si el tiempo de misión retrocede
// (reinicio de aviónica) el reloj continúa desde donde iba.
class RelojCSV
{
public:
    double avanzar(std::optional<double> t);
    double transcurrido() const { return m_transcurrido; }

private:
    double m_transcurrido = 0.0;
    std::optional<double> m_ultimo;
};

} // namespace Tele
