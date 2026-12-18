// Panel de gráficas: Altitud, Velocidad vertical, Presión, Temperatura,
// Voltaje, Corriente, velocidad por eje y magnitud de velocidad (integradas
// de las aceleraciones). En modo compacto solo presión, temp., voltaje y corriente.
import QtQuick
import QtQuick.Layouts
import Centinela

Card {
    id: pg
    property bool compacto: false

    readonly property var defs: ({
        altitud:   { titulo: "Altitud",            unidad: "m",   color: "serieAltitud",   dec: 1, serie: SeriesStore.Altitud },
        velocidad: { titulo: "Velocidad vertical", unidad: "m/s", color: "serieVelocidad", dec: 2, serie: SeriesStore.Velocidad },
        presion:   { titulo: "Presión",            unidad: "hPa", color: "seriePresion",   dec: 2, serie: SeriesStore.Presion },
        temp:      { titulo: "Temperatura",        unidad: "°C",  color: "serieTemp",      dec: 1, serie: SeriesStore.Temp },
        voltaje:   { titulo: "Voltaje",            unidad: "V",   color: "serieVoltaje",   dec: 2, serie: SeriesStore.Voltaje },
        corriente: { titulo: "Corriente",          unidad: "mA",  color: "serieCorriente", dec: 1, serie: SeriesStore.Corriente },
        velEjes:   { titulo: "Velocidad por eje",  unidad: "m/s", color: "serieEjeX",      dec: 2, serie: SeriesStore.VelX,
                     extras: [SeriesStore.VelY, SeriesStore.VelZ], coloresExtra: ["serieEjeY", "serieEjeZ"],
                     nombres: ["X", "Y", "Z"] },
        velMag:    { titulo: "Magnitud de velocidad", unidad: "m/s", color: "serieVelMag", dec: 2, serie: SeriesStore.VelMag }
    })
    readonly property var claves: compacto ? ["presion", "temp", "voltaje", "corriente"]
                                           : ["altitud", "velocidad", "velEjes", "velMag",
                                              "presion", "temp", "voltaje", "corriente"]

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        TitleLabel { text: "TELEMETRÍA" }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: pg.compacto ? 1 : 2
            rowSpacing: pg.compacto ? 8 : 10
            columnSpacing: 10

            Repeater {
                model: pg.claves
                delegate: PlotCard {
                    required property string modelData
                    readonly property var def: pg.defs[modelData]
                    titulo: def.titulo
                    unidad: def.unidad
                    color: Theme[def.color]
                    decimales: def.dec
                    serie: def.serie
                    seriesExtra: def.extras || []
                    coloresExtra: (def.coloresExtra || []).map(c => Theme[c])
                    nombres: def.nombres || []
                    ventana: 30
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    Layout.preferredHeight: 1
                    Layout.minimumHeight: 100
                }
            }
        }
    }
}
