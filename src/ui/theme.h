// AÑO: 2026 CREADOR: Christian Yael Ramírez León
//
// Motor de temas de CENTINELA II.
//
// TODO color de la aplicación sale de aquí. Los componentes QML nunca
// escriben un hexadecimal a mano: enlazan `Theme.<clave>`; al cambiar de tema
// se emite `changed` y los bindings se re-evalúan solos.

#pragma once

#include <QColor>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Theme : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(bool dark READ dark NOTIFY changed)
    Q_PROPERTY(QString fontFamily READ fontFamily CONSTANT)
    Q_PROPERTY(QString monoFamily READ monoFamily CONSTANT)

    // Superficies
    Q_PROPERTY(QColor bg READ bg NOTIFY changed)
    Q_PROPERTY(QColor surface READ surface NOTIFY changed)
    Q_PROPERTY(QColor surfaceAlt READ surfaceAlt NOTIFY changed)
    Q_PROPERTY(QColor surfaceTop READ surfaceTop NOTIFY changed)
    Q_PROPERTY(QColor surfaceBottom READ surfaceBottom NOTIFY changed)
    Q_PROPERTY(QColor surfaceAltTop READ surfaceAltTop NOTIFY changed)
    Q_PROPERTY(QColor surfaceAltBottom READ surfaceAltBottom NOTIFY changed)
    Q_PROPERTY(QColor border READ border NOTIFY changed)
    Q_PROPERTY(QColor grid READ grid NOTIFY changed)
    // Texto
    Q_PROPERTY(QColor text READ text NOTIFY changed)
    Q_PROPERTY(QColor textMuted READ textMuted NOTIFY changed)
    Q_PROPERTY(QColor textDisabled READ textDisabled NOTIFY changed)
    // Acento
    Q_PROPERTY(QColor accent READ accent NOTIFY changed)
    Q_PROPERTY(QColor accentHover READ accentHover NOTIFY changed)
    Q_PROPERTY(QColor accentPress READ accentPress NOTIFY changed)
    Q_PROPERTY(QColor onAccent READ onAccent NOTIFY changed)
    // Estados
    Q_PROPERTY(QColor success READ success NOTIFY changed)
    Q_PROPERTY(QColor warning READ warning NOTIFY changed)
    Q_PROPERTY(QColor danger READ danger NOTIFY changed)
    Q_PROPERTY(QColor info READ info NOTIFY changed)
    Q_PROPERTY(QColor onStatus READ onStatus NOTIFY changed)
    // Series de gráficas
    Q_PROPERTY(QColor seriePresion READ seriePresion NOTIFY changed)
    Q_PROPERTY(QColor serieTemp READ serieTemp NOTIFY changed)
    Q_PROPERTY(QColor serieVoltaje READ serieVoltaje NOTIFY changed)
    Q_PROPERTY(QColor serieCorriente READ serieCorriente NOTIFY changed)
    Q_PROPERTY(QColor serieAltitud READ serieAltitud NOTIFY changed)
    Q_PROPERTY(QColor serieVelocidad READ serieVelocidad NOTIFY changed)
    Q_PROPERTY(QColor seriePaquetes READ seriePaquetes NOTIFY changed)
    Q_PROPERTY(QColor serieEjeX READ serieEjeX NOTIFY changed)
    Q_PROPERTY(QColor serieEjeY READ serieEjeY NOTIFY changed)
    Q_PROPERTY(QColor serieEjeZ READ serieEjeZ NOTIFY changed)
    Q_PROPERTY(QColor serieVelMag READ serieVelMag NOTIFY changed)
    // Escena 3D
    Q_PROPERTY(QColor escenaFondo READ escenaFondo NOTIFY changed)
    Q_PROPERTY(QColor escenaGrid READ escenaGrid NOTIFY changed)
    Q_PROPERTY(QColor escenaCentro READ escenaCentro NOTIFY changed)

public:
    enum Clave {
        Bg, Surface, SurfaceAlt, SurfaceTop, SurfaceBottom, SurfaceAltTop, SurfaceAltBottom,
        Border, Grid, Text, TextMuted, TextDisabled,
        Accent, AccentHover, AccentPress, OnAccent,
        Success, Warning, Danger, Info, OnStatus,
        SeriePresion, SerieTemp, SerieVoltaje, SerieCorriente, SerieAltitud, SerieVelocidad,
        SeriePaquetes, SerieEjeX, SerieEjeY, SerieEjeZ, SerieVelMag,
        EscenaFondo, EscenaGrid, EscenaCentro,
        NumClaves
    };

    static Theme* instance();
    static Theme* create(QQmlEngine*, QJSEngine*);

    QString name() const { return m_name; }
    bool dark() const { return m_name == QLatin1String("oscuro"); }
    QString fontFamily() const { return m_fontFamily; }
    QString monoFamily() const { return m_monoFamily; }
    void setFontFamilies(const QString& family, const QString& mono);

    QColor color(Clave c) const { return m_colors[c]; }

    Q_INVOKABLE void setTema(const QString& nombre, bool guardar = true);
    Q_INVOKABLE void toggle();

    QColor bg() const { return m_colors[Bg]; }
    QColor surface() const { return m_colors[Surface]; }
    QColor surfaceAlt() const { return m_colors[SurfaceAlt]; }
    QColor surfaceTop() const { return m_colors[SurfaceTop]; }
    QColor surfaceBottom() const { return m_colors[SurfaceBottom]; }
    QColor surfaceAltTop() const { return m_colors[SurfaceAltTop]; }
    QColor surfaceAltBottom() const { return m_colors[SurfaceAltBottom]; }
    QColor border() const { return m_colors[Border]; }
    QColor grid() const { return m_colors[Grid]; }
    QColor text() const { return m_colors[Text]; }
    QColor textMuted() const { return m_colors[TextMuted]; }
    QColor textDisabled() const { return m_colors[TextDisabled]; }
    QColor accent() const { return m_colors[Accent]; }
    QColor accentHover() const { return m_colors[AccentHover]; }
    QColor accentPress() const { return m_colors[AccentPress]; }
    QColor onAccent() const { return m_colors[OnAccent]; }
    QColor success() const { return m_colors[Success]; }
    QColor warning() const { return m_colors[Warning]; }
    QColor danger() const { return m_colors[Danger]; }
    QColor info() const { return m_colors[Info]; }
    QColor onStatus() const { return m_colors[OnStatus]; }
    QColor seriePresion() const { return m_colors[SeriePresion]; }
    QColor serieTemp() const { return m_colors[SerieTemp]; }
    QColor serieVoltaje() const { return m_colors[SerieVoltaje]; }
    QColor serieCorriente() const { return m_colors[SerieCorriente]; }
    QColor serieAltitud() const { return m_colors[SerieAltitud]; }
    QColor serieVelocidad() const { return m_colors[SerieVelocidad]; }
    QColor seriePaquetes() const { return m_colors[SeriePaquetes]; }
    QColor serieEjeX() const { return m_colors[SerieEjeX]; }
    QColor serieEjeY() const { return m_colors[SerieEjeY]; }
    QColor serieEjeZ() const { return m_colors[SerieEjeZ]; }
    QColor serieVelMag() const { return m_colors[SerieVelMag]; }
    QColor escenaFondo() const { return m_colors[EscenaFondo]; }
    QColor escenaGrid() const { return m_colors[EscenaGrid]; }
    QColor escenaCentro() const { return m_colors[EscenaCentro]; }

Q_SIGNALS:
    void changed();

private:
    explicit Theme(QObject* parent = nullptr);
    void aplicarPaleta();

    QString m_name = QStringLiteral("oscuro");
    QString m_fontFamily = QStringLiteral("sans-serif");
    QString m_monoFamily = QStringLiteral("monospace");
    QColor m_colors[NumClaves];
};
