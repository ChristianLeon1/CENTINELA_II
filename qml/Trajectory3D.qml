// Gráfica 3D de trayectoria (Este, Norte, Altitud) en Qt Quick 3D.
// Arrastrar = orbitar, rueda = zoom, doble clic = vista por defecto.
import QtQuick
import QtQuick3D
import QtQuick3D.Helpers
import Centinela

Item {
    id: tr
    property alias geometria: traj

    readonly property real k: 100            // semilado de la caja normalizada
    readonly property real s: k / traj.radius
    readonly property real distanciaDef: 430
    readonly property vector3d rotacionDef: Qt.vector3d(-28, -35, 0)

    property point pE
    property point pN
    property point pA

    function aEscena(p) {
        return Qt.vector3d((p.x - traj.center.x) * s, (p.y - traj.center.y) * s, (p.z - traj.center.z) * s)
    }
    function rejilla() {
        const p = []
        for (let i = 0; i <= 10; ++i) {
            const v = -k + i * 2 * k / 10
            p.push(Qt.vector3d(v, -k, -k), Qt.vector3d(v, -k, k))
            p.push(Qt.vector3d(-k, -k, v), Qt.vector3d(k, -k, v))
        }
        return p
    }
    function conSigno(v, d) { return (v >= 0 ? "+" : "") + v.toFixed(d) }
    function actualizarEtiquetas() {
        if (!tr.visible || vista.width <= 0 || vista.height <= 0)
            return
        const e = vista.mapFrom3DScene(Qt.vector3d(k, -k, k))
        const n = vista.mapFrom3DScene(Qt.vector3d(-k, -k, -k))
        const a = vista.mapFrom3DScene(Qt.vector3d(-k, k, k))
        pE = Qt.point(e.x, e.y)
        pN = Qt.point(n.x, n.y)
        pA = Qt.point(a.x, a.y)
    }
    function reiniciarVista() {
        orbita.eulerRotation = rotacionDef
        orbita.position = Qt.vector3d(0, 0, 0)
        camara.position = Qt.vector3d(0, 0, distanciaDef)
    }

    TrajectoryGeometry {
        id: traj
        track: Backend.track
    }

    View3D {
        id: vista
        anchors.fill: parent
        camera: camara
        environment: SceneEnvironment {
            backgroundMode: SceneEnvironment.Transparent
            antialiasingMode: SceneEnvironment.MSAA
            antialiasingQuality: SceneEnvironment.High
        }

        Node {
            id: orbita
            eulerRotation: tr.rotacionDef
            PerspectiveCamera {
                id: camara
                z: tr.distanciaDef
                fieldOfView: 45
                clipNear: 1
                clipFar: 5000
            }
        }

        // Rejilla del piso
        Model {
            geometry: LineSetGeometry { points: tr.rejilla() }
            materials: PrincipledMaterial { lighting: PrincipledMaterial.NoLighting; baseColor: Theme.grid }
        }
        // Ejes desde la esquina
        Model {
            geometry: LineSetGeometry { points: [Qt.vector3d(-tr.k, -tr.k, tr.k), Qt.vector3d(tr.k, -tr.k, tr.k)] }
            materials: PrincipledMaterial { lighting: PrincipledMaterial.NoLighting; baseColor: Theme.seriePresion; lineWidth: 2 }
        }
        Model {
            geometry: LineSetGeometry { points: [Qt.vector3d(-tr.k, -tr.k, tr.k), Qt.vector3d(-tr.k, -tr.k, -tr.k)] }
            materials: PrincipledMaterial { lighting: PrincipledMaterial.NoLighting; baseColor: Theme.serieCorriente; lineWidth: 2 }
        }
        Model {
            geometry: LineSetGeometry { points: [Qt.vector3d(-tr.k, -tr.k, tr.k), Qt.vector3d(-tr.k, tr.k, tr.k)] }
            materials: PrincipledMaterial { lighting: PrincipledMaterial.NoLighting; baseColor: Theme.serieTemp; lineWidth: 2 }
        }

        // Trayectoria en metros reales, escalada a la caja normalizada
        Node {
            scale: Qt.vector3d(tr.s, tr.s, tr.s)
            position: Qt.vector3d(-traj.center.x * tr.s, -traj.center.y * tr.s, -traj.center.z * tr.s)

            Model {
                geometry: traj
                materials: PrincipledMaterial {
                    lighting: PrincipledMaterial.NoLighting
                    baseColor: Theme.accent
                    lineWidth: 2.4
                }
            }
            // Sombra sobre el piso: la misma geometría aplastada en Y
            Model {
                geometry: traj
                scale: Qt.vector3d(1, 0.0001, 1)
                y: traj.minAlt * (1 - 0.0001)
                materials: PrincipledMaterial {
                    lighting: PrincipledMaterial.NoLighting
                    baseColor: Theme.textDisabled
                    opacity: 0.8
                    lineWidth: 1.2
                }
            }
        }

        // Origen (verde) y posición actual (rojo)
        Model {
            visible: traj.pointCount > 0
            source: "#Sphere"
            position: tr.aEscena(traj.firstPoint)
            scale: Qt.vector3d(0.035, 0.035, 0.035)
            materials: PrincipledMaterial { lighting: PrincipledMaterial.NoLighting; baseColor: Theme.success }
        }
        Model {
            visible: traj.pointCount > 0
            source: "#Sphere"
            position: tr.aEscena(traj.lastPoint)
            scale: Qt.vector3d(0.05, 0.05, 0.05)
            materials: PrincipledMaterial { lighting: PrincipledMaterial.NoLighting; baseColor: Theme.danger }
        }
    }

    OrbitCameraController {
        anchors.fill: vista
        origin: orbita
        camera: camara
    }
    TapHandler {
        onDoubleTapped: tr.reiniciarVista()
    }

    Connections {
        target: orbita
        function onEulerRotationChanged() { tr.actualizarEtiquetas() }
        function onPositionChanged() { tr.actualizarEtiquetas() }
    }
    Connections {
        target: camara
        function onPositionChanged() { tr.actualizarEtiquetas() }
    }
    onVisibleChanged: Qt.callLater(actualizarEtiquetas)
    onWidthChanged: Qt.callLater(actualizarEtiquetas)
    onHeightChanged: Qt.callLater(actualizarEtiquetas)
    Component.onCompleted: Qt.callLater(actualizarEtiquetas)

    // Etiquetas de los ejes (proyectadas a 2D)
    CText { text: "E"; color: Theme.seriePresion; font.pixelSize: 11; x: tr.pE.x + 4; y: tr.pE.y - height - 2 }
    CText { text: "N"; color: Theme.serieCorriente; font.pixelSize: 11; x: tr.pN.x + 4; y: tr.pN.y - height - 2 }
    CText { text: "ALT"; color: Theme.serieTemp; font.pixelSize: 11; x: tr.pA.x + 4; y: tr.pA.y - height - 2 }

    MutedLabel {
        x: 10; y: 6
        width: tr.width - 20
        font.pixelSize: 11
        text: traj.pointCount > 0
              ? "E " + tr.conSigno(traj.lastENU.x, 1) + " m   N " + tr.conSigno(traj.lastENU.y, 1)
                + " m   ALT " + traj.lastENU.z.toFixed(1) + " m\nEscala: " + (traj.radius * 2).toFixed(0)
                + " m por lado   ·   Puntos: " + traj.pointCount
              : "Esperando fix GPS para trazar trayectoria…"
    }
    MutedLabel {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 10
        font.pixelSize: 11
        text: "Arrastrar: orbitar · Rueda: zoom · Doble clic: reiniciar"
    }
}
