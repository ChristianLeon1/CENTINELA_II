// AÑO: 2026 CREADOR: Ramírez León Christian Yael

#include "telemetria.h"

#include <QFile>

#include <charconv>
#include <climits>
#include <cmath>
#include <variant>

namespace Tele {

namespace {

template <class... Ts>
struct Overloaded : Ts...
{
    using Ts::operator()...;
};
template <class... Ts>
Overloaded(Ts...) -> Overloaded<Ts...>;

using Destino = std::variant<double Frame::*, int Frame::*, QString Frame::*>;

struct Campo
{
    const char* nombre;
    Destino destino;
};

// -------------------------------------------------------------
// ESQUEMA 1: TRAMA DE 25 COLUMNAS (NUEVO CSV / ARDUINO)
// -------------------------------------------------------------
const Campo kEsquema25[] = {
    {"q1", &Frame::q1}, {"q2", &Frame::q2}, {"q3", &Frame::q3}, {"q0", &Frame::q0},
    {"ax", &Frame::ax}, {"ay", &Frame::ay}, {"az", &Frame::az},
    {"alt_amsl", &Frame::altAmsl}, {"alt_rel", &Frame::altRel}, {"alt_max", &Frame::altMax},
    {"temp", &Frame::temp}, {"num_sat", &Frame::numSat},
    {"lat", &Frame::lat}, {"lon", &Frame::lon},
    {"hora_gps_h", &Frame::horaH}, {"hora_gps_m", &Frame::horaM}, {"hora_gps_s", &Frame::horaS},
    {"compass", &Frame::compass}, {"ultimo_comando", &Frame::ultimoComando},
    {"fase_actual", &Frame::fase}, {"origen_disparo", &Frame::origenDisparo},
    {"vbat", &Frame::vbat}, {"current", &Frame::current},
    {"bat_porcentaje", &Frame::bat}, {"t_mision", &Frame::tMision},
};

// -------------------------------------------------------------
// ESQUEMA 2: TRAMA DE 28 COLUMNAS (AVIÓNICA EXTENDIDA)
// -------------------------------------------------------------
const Campo kEsquema28[] = {
    {"q1", &Frame::q1}, {"q2", &Frame::q2}, {"q3", &Frame::q3}, {"q0", &Frame::q0},
    {"ax", &Frame::ax}, {"ay", &Frame::ay}, {"az", &Frame::az},
    {"alt_amsl", &Frame::altAmsl}, {"alt_rel", &Frame::altRel}, {"alt_max", &Frame::altMax},
    {"temp", &Frame::temp}, {"num_sat", &Frame::numSat},
    {"lat", &Frame::lat}, {"lon", &Frame::lon}, {"alt_gps", &Frame::altGps},
    {"hora_gps_h", &Frame::horaH}, {"hora_gps_m", &Frame::horaM}, {"hora_gps_s", &Frame::horaS},
    {"compass", &Frame::compass}, {"ultimo_comando", &Frame::ultimoComando},
    {"fase_actual", &Frame::fase}, {"origen_disparo", &Frame::origenDisparo},
    {"edo_sd", &Frame::edoSd}, {"estado_mosfet", &Frame::estadoMosfet},
    {"vbat", &Frame::vbat}, {"current", &Frame::current},
    {"bat_porcentaje", &Frame::bat}, {"t_mision", &Frame::tMision},
};

static_assert(std::size(kEsquema25) == 25);
static_assert(std::size(kEsquema28) == 28);

// Equivalente a float(x) de Python para campos ya recortados
bool aDouble(const QByteArray& s, double& v)
{
    const char* b = s.constData();
    const char* e = b + s.size();
    if (b != e && *b == '+')
        ++b;
    if (b == e)
        return false;
    const auto r = std::from_chars(b, e, v);
    return r.ec == std::errc() && r.ptr == e;
}

// Equivalente a int(round(float(x))) de Python (redondeo bancario)
bool aEntero(const QByteArray& s, int& v)
{
    double d = 0;
    if (!aDouble(s, d) || !std::isfinite(d))
        return false;
    const double r = std::nearbyint(d);
    if (r < double(INT_MIN) || r > double(INT_MAX))
        return false;
    v = int(r);
    return true;
}

const char* const kEncabezadosConocidos[] = {"g_qI", "Contador_Paquetes_GS", "Q1_x", "altitudAMSL"};

} // namespace

const QList<QByteArray>& csvHeader()
{
    static const QList<QByteArray> h = {
        "Contador_Paquetes_GS",
        "Q1_x", "Q2_y", "Q3_z", "Q0_w",
        "Acc_x", "Acc_y", "Acc_z",
        "Altitud_AMSL", "Altitud_Relativa", "Altitud_Maxima",
        "Temperatura", "Num_Sat", "Latitud", "Longitud",
        "Hora_GPS", "Minutos_GPS", "Segundos_GPS",
        "Brujula", "Ultimo_Comando", "Estado_Sistema", "Origen_Disparo",
        "Voltaje_V", "Corriente_mA", "Bateria_Pct", "Tiempo_Segundos",
        "Velocidad_Calculada_Z",
    };
    return h;
}

QString Frame::horaGps() const
{
    return QStringLiteral("%1:%2:%3")
        .arg(horaH, 2, 10, QLatin1Char('0'))
        .arg(horaM, 2, 10, QLatin1Char('0'))
        .arg(horaS, 2, 10, QLatin1Char('0'));
}

QString Frame::etapa() const { return etapaNombre(fase); }

QString ErrorTrama::mensaje() const
{
    return QStringLiteral("Error de formato en campo %1 (idx %2)").arg(campo).arg(idx);
}

Parse parseTrama(const QList<QByteArray>& partes, Frame& f, ErrorTrama* err)
{
    const Campo* esquema = nullptr;
    const qsizetype n = partes.size();
    if (n == 25)
        esquema = kEsquema25;
    else if (n == 28)
        esquema = kEsquema28;
    else
        return Parse::ColumnasInvalidas;

    f = Frame{};
    for (qsizetype i = 0; i < n; ++i) {
        const Campo& c = esquema[i];
        const QByteArray& s = partes[i];
        bool ok = true;
        std::visit(Overloaded{
                       [&](double Frame::*m) { ok = aDouble(s, f.*m); },
                       [&](int Frame::*m) { ok = aEntero(s, f.*m); },
                       [&](QString Frame::*m) { f.*m = QString::fromUtf8(s); },
                   },
                   c.destino);
        if (!ok) {
            if (err) {
                err->campo = QString::fromLatin1(c.nombre);
                err->idx = int(i);
            }
            return Parse::ErrorCampo;
        }
    }

    // Decimales con los que viene alt_rel (índice 8 en ambos esquemas)
    {
        const QByteArray& s = partes[8];
        const qsizetype punto = s.indexOf('.');
        if (punto >= 0) {
            qsizetype fin = punto + 1;
            while (fin < s.size() && s[fin] >= '0' && s[fin] <= '9')
                ++fin;
            f.altRelDecimales = int(fin - punto - 1);
        }
    }

    if (n == 25)
        f.altGps = f.altAmsl;
    // La trama no trae presión: se reconstruye desde la altitud barométrica
    f.presion = presionDesdeAltitud(f.altAmsl);
    return Parse::Ok;
}

bool extraerTramaCsv(const QByteArray& lineaCruda, QList<QByteArray>& partes)
{
    const QByteArray linea = lineaCruda.trimmed();
    if (linea.isEmpty())
        return false;
    for (const char* h : kEncabezadosConocidos)
        if (linea.contains(h))
            return false;

    partes.clear();
    const QList<QByteArray> crudas = linea.split(',');
    partes.reserve(crudas.size());
    for (const QByteArray& p : crudas) {
        QByteArray t = p.trimmed();
        if (!t.isEmpty())
            partes.append(std::move(t));
    }

    switch (partes.size()) {
    case 27:  // Log GS: contador + 25 datos + Vel_Z
        partes = partes.mid(1, 25);
        return true;
    case 30:  // Log GS antiguo: contador + 28 datos + Vel_Z
        partes = partes.mid(1, 28);
        return true;
    case 25:
    case 28:  // Trama directa
        return true;
    default:
        return false;
    }
}

std::optional<double> tiempoTrama(const QList<QByteArray>& partes)
{
    double t = 0;
    if (partes.isEmpty() || !aDouble(partes.constLast(), t))
        return std::nullopt;
    return t;
}

bool gpsFixValido(int numSat, double lat, double lon)
{
    return numSat >= MIN_SAT_FIX && !(lat == 0.0 && lon == 0.0);
}

double presionDesdeAltitud(double altM)
{
    const double base = 1.0 - 2.25577e-5 * altM;
    return base > 0 ? P0_HPA * std::pow(base, 5.25588) : 0.0;
}

QString etapaNombre(int fase)
{
    // Máquina de Estados Finitos (FSM) de la aviónica
    switch (fase) {
    case 0: return QStringLiteral("RAMPA / ESPERA");
    case 1: return QStringLiteral("ASCENSO");
    case 2: return QStringLiteral("APOGEO");
    case 3: return QStringLiteral("DESPLIEGUE");
    case 4: return QStringLiteral("DESCENSO FINAL");
    default: return QStringLiteral("DESCONOCIDO");
    }
}

QString formatoTiempo(double seg)
{
    seg = std::max(0.0, seg);
    const double m = std::floor(seg / 60.0);
    const double s = seg - m * 60.0;
    return QString::asprintf("%02d:%04.1f", int(m), s);
}

double duracionCsv(const QString& ruta)
{
    QFile f(ruta);
    if (!f.open(QIODevice::ReadOnly))
        return -1.0;
    RelojCSV reloj;
    QList<QByteArray> partes;
    while (!f.atEnd()) {
        const QByteArray linea = f.readLine();
        if (extraerTramaCsv(linea, partes))
            reloj.avanzar(tiempoTrama(partes));
    }
    return reloj.transcurrido();
}

// ------------------------------------------------------------------
void EstimadorVelocidad::reset()
{
    m_win.clear();
    m_valor = 0.0;
}

double EstimadorVelocidad::update(double t, double h)
{
    // Reinicio de aviónica / tiempo que retrocede: empezar de cero
    if (!m_win.empty() && t < m_win.back().first)
        m_win.clear();

    m_win.emplace_back(t, h);
    while (m_win.back().first - m_win.front().first > m_ventana)
        m_win.pop_front();

    const std::size_t n = m_win.size();
    if (n < 3)
        return m_valor;  // muy pocas muestras (p. ej. tras un hueco)

    double tMean = 0, hMean = 0;
    for (const auto& [ti, hi] : m_win) {
        tMean += ti;
        hMean += hi;
    }
    tMean /= double(n);
    hMean /= double(n);

    double num = 0, den = 0;
    for (const auto& [ti, hi] : m_win) {
        const double dt = ti - tMean;
        num += dt * (hi - hMean);
        den += dt * dt;
    }
    if (den > 0)
        m_valor = num / den;
    return m_valor;
}

std::optional<double> EstimadorTasa::update(double t, qint64 conteo)
{
    if (!m_win.empty() && (t < m_win.back().first || conteo < m_win.back().second))
        m_win.clear();  // reinicio de aviónica o de sesión
    m_win.emplace_back(t, conteo);
    while (m_win.size() > 2 && m_win.back().first - m_win[1].first >= m_ventana)
        m_win.pop_front();
    const double dt = m_win.back().first - m_win.front().first;
    if (dt <= 0)
        return std::nullopt;
    return double(m_win.back().second - m_win.front().second) / dt;
}

void IntegradorVelocidad::actualizarGps(const Frame& f)
{
    if (f.numSat < kMinSatVel || (f.lat == 0.0 && f.lon == 0.0))
        return;
    const double seg = f.horaH * 3600.0 + f.horaM * 60.0 + f.horaS;  // hora GPS
    if (!m_gpsPrevio) {
        m_gpsPrevio = true;
        m_gpsLat = f.lat; m_gpsLon = f.lon; m_gpsSeg = seg;
        return;
    }
    double dtGps = seg - m_gpsSeg;
    if (dtGps < -43200)
        dtGps += 86400;  // cambio de día
    if (dtGps < 1.0)
        return;          // la posición se actualiza ~1 vez por segundo
    if (dtGps <= 5.0) {
        // Distancia por haversine
        constexpr double R = 6371000.0;
        const double p1 = m_gpsLat * M_PI / 180, p2 = f.lat * M_PI / 180;
        const double dp = p2 - p1, dl = (f.lon - m_gpsLon) * M_PI / 180;
        const double h = std::sin(dp / 2) * std::sin(dp / 2)
                         + std::cos(p1) * std::cos(p2) * std::sin(dl / 2) * std::sin(dl / 2);
        m_velGps = 2 * R * std::asin(std::sqrt(std::min(1.0, h))) / dtGps;
        m_tVelGps = f.tMision;
    }
    m_gpsLat = f.lat; m_gpsLon = f.lon; m_gpsSeg = seg;
}

void IntegradorVelocidad::reset()
{
    m_previo = false;
    m_gpsPrevio = false;
    m_tVelGps = -1e9;
    m_sesgoIni = false;
    m_win.clear();
    m_sum = m_sum2 = 0;
    m_v = Vel{};
}

IntegradorVelocidad::Vel IntegradorVelocidad::update(const Frame& f, double velZBaro)
{
    // --- Aceleración del sensor rotada al mundo: a' = q · a · q* ---
    double w = f.q0, qx = f.q1, qy = f.q2, qz = f.q3;
    const double n = std::sqrt(w * w + qx * qx + qy * qy + qz * qz);
    if (n > 1e-9) {
        w /= n; qx /= n; qy /= n; qz /= n;
    } else {
        w = 1; qx = qy = qz = 0;  // cuaternión vacío (arranque de la IMU)
    }
    const double ax = f.ax, ay = f.ay, az = f.az;
    // t = 2·(u × a);  a' = a + w·t + u × t
    const double tx = 2 * (qy * az - qz * ay);
    const double ty = 2 * (qz * ax - qx * az);
    const double tz = 2 * (qx * ay - qy * ax);
    const double aw[3] = {
        ax + w * tx + (qy * tz - qz * ty),
        ay + w * ty + (qz * tx - qx * tz),
        az + w * tz + (qx * ty - qy * tx),
    };
    const double modulo = std::sqrt(ax * ax + ay * ay + az * az);

    // Sesgo inicial según el tipo de dato: con gravedad o ya lineal
    if (!m_sesgoIni) {
        m_sesgo[0] = m_sesgo[1] = 0;
        m_sesgo[2] = modulo > kGravedad / 2 ? kGravedad : 0.0;
        m_sesgoIni = true;
    }

    actualizarGps(f);

    const double dt = m_previo ? f.tMision - m_t : 0.0;
    if (m_previo && dt < 0) {
        // Reinicio de aviónica: empezar de cero
        m_v = Vel{};
        m_win.clear();
        m_sum = m_sum2 = 0;
    }

    // --- Detector de reposo: |a| estable durante kVentanaQuietoS ---
    m_win.emplace_back(f.tMision, modulo);
    m_sum += modulo;
    m_sum2 += modulo * modulo;
    while (m_win.size() > 1 && m_win.back().first - m_win.front().first > kVentanaQuietoS) {
        m_sum -= m_win.front().second;
        m_sum2 -= m_win.front().second * m_win.front().second;
        m_win.pop_front();
    }
    const double cuenta = double(m_win.size());
    const double media = m_sum / cuenta;
    const double sd = std::sqrt(std::max(0.0, m_sum2 / cuenta - media * media));
    const double moduloReposo = std::sqrt(m_sesgo[0] * m_sesgo[0] + m_sesgo[1] * m_sesgo[1]
                                          + m_sesgo[2] * m_sesgo[2]);
    const bool acelQuieta = cuenta >= 10 && sd < kSdQuieto
                            && std::abs(media - moduloReposo) < kToleranciaQuieto;
    // En rampa basta con la aceleración quieta (el barómetro en tierra es
    // ruidoso), pero nunca sin ella: la bandera de etapa cambia con retraso
    // y el arranque del motor ocurre todavía en fase 0.
    const bool quieto = acelQuieta && (f.fase == 0 || std::abs(velZBaro) < kVelBaroQuieto);

    double alin[3] = {aw[0] - m_sesgo[0], aw[1] - m_sesgo[1], aw[2] - m_sesgo[2]};

    if (quieto) {
        // ZUPT: velocidad nula y re-estimación del sesgo en el marco del mundo
        m_v = Vel{};
        if (m_previo && dt > 0 && dt <= kMaxDt) {
            const double k = dt / (kTauSesgo + dt);
            for (int i = 0; i < 3; ++i)
                m_sesgo[i] += k * (aw[i] - m_sesgo[i]);
        }
        alin[0] = alin[1] = alin[2] = 0;
    } else if (m_previo && dt > 0 && dt <= kMaxDt) {
        m_v.x += 0.5 * (alin[0] + m_a[0]) * dt;
        m_v.y += 0.5 * (alin[1] + m_a[1]) * dt;
        m_v.z += 0.5 * (alin[2] + m_a[2]) * dt;
        // Vertical: el barómetro corrige la deriva lenta
        m_v.z += (velZBaro - m_v.z) * (dt / (kTauBaro + dt));
        // Horizontal: la rapidez tiende a la velocidad sobre el suelo del GPS
        const double tGps = f.tMision - m_tVelGps;
        if (tGps >= 0 && tGps <= kVigenciaGps) {
            const double hor = std::hypot(m_v.x, m_v.y);
            if (hor > 1e-3) {
                const double nueva = hor + (m_velGps - hor) * (dt / (kTauGps + dt));
                m_v.x *= nueva / hor;
                m_v.y *= nueva / hor;
            }
        }
    }

    m_previo = true;
    m_t = f.tMision;
    std::copy(alin, alin + 3, m_a);
    m_v.quieto = quieto;
    m_v.mag = std::sqrt(m_v.x * m_v.x + m_v.y * m_v.y + m_v.z * m_v.z);
    return m_v;
}

double RelojCSV::avanzar(std::optional<double> t)
{
    if (t) {
        if (m_ultimo && *t >= *m_ultimo)
            m_transcurrido += *t - *m_ultimo;
        m_ultimo = t;
    }
    return m_transcurrido;
}

} // namespace Tele
