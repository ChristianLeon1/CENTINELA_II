// AÑO: 2026 CREADOR: Christian Yael Ramírez León

#include "theme.h"

#include "configmanager.h"

#include <QJSEngine>

namespace {

struct Par
{
    const char* oscuro;
    const char* claro;
};

// Mismo orden que Theme::Clave. Paleta oscura: carbón cálido + pizarra,
// acento plata. Paleta clara: espejo con fondo plata y texto carbón.
const Par kPaleta[Theme::NumClaves] = {
    {"#231F20", "#E4E8EB"},  // bg
    {"#2E3740", "#FBFAF7"},  // surface
    {"#38424C", "#F0F2F4"},  // surface_alt
    {"#36414B", "#FFFFFF"},  // surface_top
    {"#262D34", "#EEF1F3"},  // surface_bottom
    {"#3E4953", "#F7F8F9"},  // surface_alt_top
    {"#313A43", "#E6EAEE"},  // surface_alt_bottom
    {"#555D66", "#C3CDD8"},  // border
    {"#414A54", "#DEE3E8"},  // grid
    {"#F5F1E7", "#231F20"},  // text
    {"#A3ADB8", "#555D66"},  // text_muted
    {"#6B737C", "#A1A9B1"},  // text_disabled
    {"#C3CDD8", "#2E3740"},  // accent
    {"#ECF0F1", "#455261"},  // accent_hover
    {"#A7B3C0", "#231F20"},  // accent_press
    {"#231F20", "#F5F1E7"},  // on_accent
    {"#7CC79A", "#2F8A57"},  // success
    {"#E3B565", "#B5771E"},  // warning
    {"#E2726B", "#C0453D"},  // danger
    {"#8DB4DA", "#3A6B9F"},  // info
    {"#231F20", "#FBFAF7"},  // on_status
    {"#9DB7CE", "#4F6A83"},  // serie_presion   (azul acero)
    {"#D8B98E", "#8A6B42"},  // serie_temp      (arena)
    {"#B4AACB", "#6B6287"},  // serie_voltaje   (lavanda grisácea)
    {"#93BFAE", "#4C7767"},  // serie_corriente (salvia)
    {"#C9A9A6", "#86605C"},  // serie_altitud   (rosa ceniza)
    {"#A9C1D9", "#3F6385"},  // serie_velocidad (celeste pizarra)
    {"#8FC7A0", "#2F8A57"},  // serie_paquetes
    {"#D9918C", "#B0473F"},  // serie_eje_x     (rojo terracota)
    {"#9CCB8F", "#4D8A3C"},  // serie_eje_y     (verde)
    {"#8FB2DE", "#3A6AA8"},  // serie_eje_z     (azul)
    {"#E0C27A", "#94701F"},  // serie_vel_mag   (ámbar)
    {"#231F20", "#E4E8EB"},  // escena_fondo
    {"#7A838C", "#8A939C"},  // escena_grid
    {"#46525E", "#FFFFFF"},  // escena_centro
};

} // namespace

Theme::Theme(QObject* parent)
    : QObject(parent)
{
    aplicarPaleta();
}

Theme* Theme::instance()
{
    static Theme* s = new Theme();
    return s;
}

Theme* Theme::create(QQmlEngine*, QJSEngine*)
{
    QJSEngine::setObjectOwnership(instance(), QJSEngine::CppOwnership);
    return instance();
}

void Theme::setFontFamilies(const QString& family, const QString& mono)
{
    m_fontFamily = family;
    m_monoFamily = mono;
}

void Theme::aplicarPaleta()
{
    const bool oscuro = dark();
    for (int i = 0; i < NumClaves; ++i)
        m_colors[i] = QColor(QLatin1String(oscuro ? kPaleta[i].oscuro : kPaleta[i].claro));
}

void Theme::setTema(const QString& nombre, bool guardar)
{
    const QString n = (nombre == QLatin1String("claro")) ? QStringLiteral("claro")
                                                          : QStringLiteral("oscuro");
    const bool cambio = (n != m_name);
    m_name = n;
    aplicarPaleta();
    if (guardar)
        ConfigManager::instance()->update({{QStringLiteral("tema"), n}});
    if (cambio)
        Q_EMIT changed();
}

void Theme::toggle()
{
    setTema(dark() ? QStringLiteral("claro") : QStringLiteral("oscuro"));
}
