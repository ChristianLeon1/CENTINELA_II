// Visor Qt Quick 3D de la orientación del CanSat (cuaterniones).
// Es UNA sola instancia para toda la aplicación: se reubica entre el
// Pre-Flight, la pestaña General y Navegación, así el modelo .glb se carga
// una sola vez.
import QtQuick
import QtQuick.Shapes
import QtQuick3D
import QtQuick3D.AssetUtils
import QtQuick3D.Helpers
import Centinela

Card {
    id: root

    // --- Vuelo en tiempo real ---
    property real qW: 1.0
    property real qX: 0.0
    property real qY: 0.0
    property real qZ: 0.0
    property real altura: 0
    // Altitud (m) hasta la que la rejilla de fondo sigue cubriendo la vista.
    // La rejilla baja altura·0.5 unidades y `altura` llega como altRel·10,
    // es decir, 5 unidades de escena por metro.
    property real alturaMaxRejilla: 2500
    readonly property real escalaRejilla: 200
    readonly property real pasoRejilla: 0.1
    // Media altura necesaria: desplazamiento máximo + margen de vista
    // (cámara a 150 u de la rejilla, FOV 60° -> ±87 u; margen extra para zoom)
    readonly property int lineasRejilla:
        Math.ceil(2 * (15 + alturaMaxRejilla * 5 + 250) / (escalaRejilla * pasoRejilla)) + 1

    // --- Mapeos, inversiones y offsets de calibración (JSON / Pre-Flight) ---
    property string mapPitch: "X"
    property string mapRoll: "Y"
    property string mapYaw: "Z"
    property bool invertPitch: false
    property bool invertRoll: false
    property bool invertYaw: false
    property real offsetPitch: 0
    property real offsetRoll: 0
    property real offsetYaw: 0
    // Conjugar el cuaternión: para sensores que reportan la rotación inversa
    // (mundo -> cuerpo en lugar de cuerpo -> mundo)
    property bool conjugar: false

    // Flechas de los ejes del sensor (Pre-Flight): reflejan al instante el
    // mapeo y la inversión, aunque todavía no lleguen datos
    property bool mostrarEjes: false
    readonly property real largoEje: 42

    // Eje del modelo (Qt Quick 3D: X pitch, Y yaw, Z roll) y sentido que le
    // corresponde al eje `s` del sensor; null si ningún ángulo lo usa
    function direccionSensor(s) {
        if (root.mapPitch === s) return { eje: "X", signo: root.invertPitch ? -1 : 1, nombre: "Pitch" }
        if (root.mapYaw === s) return { eje: "Y", signo: root.invertYaw ? -1 : 1, nombre: "Yaw" }
        if (root.mapRoll === s) return { eje: "Z", signo: root.invertRoll ? -1 : 1, nombre: "Roll" }
        return null
    }
    // Rotación que lleva +Y (sentido base de la flecha) a la dirección dada
    function rotacionFlecha(d) {
        if (!d) return Qt.vector3d(0, 0, 0)
        if (d.eje === "X") return Qt.vector3d(0, 0, d.signo > 0 ? -90 : 90)
        if (d.eje === "Z") return Qt.vector3d(d.signo > 0 ? 90 : -90, 0, 0)
        return Qt.vector3d(0, 0, d.signo > 0 ? 0 : 180)
    }

    component FlechaEje: Node {
        id: flecha
        property string sensor: "X"
        property color tono: "white"
        readonly property var dir: root.direccionSensor(sensor)
        visible: root.mostrarEjes && dir !== null
        eulerRotation: root.rotacionFlecha(dir)
        Model {
            source: "#Cylinder"
            y: root.largoEje / 2
            scale: Qt.vector3d(0.012, root.largoEje / 100, 0.012)
            materials: PrincipledMaterial { baseColor: flecha.tono; lighting: PrincipledMaterial.NoLighting }
        }
        Model {
            source: "#Sphere"
            y: root.largoEje
            scale: Qt.vector3d(0.035, 0.035, 0.035)
            materials: PrincipledMaterial { baseColor: flecha.tono; lighting: PrincipledMaterial.NoLighting }
        }
    }

    readonly property var coloresEje: ({ "X": "#e5484d", "Y": "#30a46c", "Z": "#3e8ef7" })

    // ------------------------------------------------------------------
    // Cambio de ejes sensor -> modelo
    //
    // El mapeo y las inversiones forman una matriz M de permutación con
    // signos (fila i = eje i del modelo, toma el eje p[i] del sensor con
    // signo s[i]). Una rotación R del sensor se ve en el modelo como
    // R' = M·R·Mᵀ. En cuaternión (w, v):
    //     w' = w
    //     v' = det(M) · M·v
    // El factor det(M) es la clave: el eje de rotación es un pseudovector.
    // Si el mapeo incluye un reflejo (invertir un solo eje, o intercambiar
    // dos ejes) det(M) = -1 y, sin corregirlo, el modelo gira al revés en
    // algunos ejes y la orientación deja de coincidir con la real.
    // ------------------------------------------------------------------
    readonly property var indiceEje: ({ "X": 0, "Y": 1, "Z": 2 })
    readonly property var transformacion: {
        let p = [root.indiceEje[root.mapPitch], root.indiceEje[root.mapYaw], root.indiceEje[root.mapRoll]]
        const valida = p.every(i => i !== undefined) && p[0] !== p[1] && p[1] !== p[2] && p[0] !== p[2]
        if (!valida)
            p = [0, 1, 2]   // mapeo repetido: se ignora en lugar de deformar la rotación
        const sg = [root.invertPitch ? -1 : 1, root.invertYaw ? -1 : 1, root.invertRoll ? -1 : 1]
        // Paridad de la permutación: +1 par, -1 impar
        let inversiones = 0
        for (let i = 0; i < 3; ++i)
            for (let j = i + 1; j < 3; ++j)
                if (p[i] > p[j]) ++inversiones
        const det = (inversiones % 2 ? -1 : 1) * sg[0] * sg[1] * sg[2]
        return { p: p, s: sg, det: det, valida: valida }
    }
    readonly property quaternion orientacionModelo: {
        const t = root.transformacion
        const v = [root.qX, root.qY, root.qZ]
        const k = t.det * (root.conjugar ? -1 : 1)
        const x = k * t.s[0] * v[t.p[0]]
        const y = k * t.s[1] * v[t.p[1]]
        const z = k * t.s[2] * v[t.p[2]]
        const n = Math.sqrt(root.qW * root.qW + x * x + y * y + z * z)
        return n > 1e-9 ? Qt.quaternion(root.qW / n, x / n, y / n, z / n) : Qt.quaternion(1, 0, 0, 0)
    }

    implicitHeight: 300

    Item {
        id: escena
        anchors.fill: parent
        anchors.margins: 6
        clip: true

        // Fondo: degradado radial (centro -> afuera)
        Shape {
            id: fondo
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeWidth: -1
                fillGradient: RadialGradient {
                    centerX: fondo.width / 2
                    centerY: fondo.height / 2
                    centerRadius: Math.max(fondo.width, fondo.height) * 0.72
                    focalX: centerX
                    focalY: centerY
                    GradientStop { position: 0.0; color: Theme.escenaCentro }
                    GradientStop { position: 0.55; color: Qt.tint(Theme.escenaFondo, Qt.alpha(Theme.escenaCentro, 0.35)) }
                    GradientStop { position: 1.0; color: Theme.escenaFondo }
                }
                startX: 0; startY: 0
                PathLine { x: fondo.width; y: 0 }
                PathLine { x: fondo.width; y: fondo.height }
                PathLine { x: 0; y: fondo.height }
                PathLine { x: 0; y: 0 }
            }
        }

        View3D {
            id: vista
            anchors.fill: parent

            environment: SceneEnvironment {
                backgroundMode: SceneEnvironment.Transparent
                lightProbe: Backend.hdrUrl.toString() !== "" ? probeHdr : probeCielo
                probeExposure: 1.0
                antialiasingMode: SceneEnvironment.MSAA
                antialiasingQuality: SceneEnvironment.High
            }

            // Iluminación basada en imagen (IBL): luz ambiental y reflejos PBR
            Texture {
                id: probeHdr
                source: Backend.hdrUrl
                mappingMode: Texture.LightProbe
            }
            Texture {
                id: probeCielo
                textureData: ProceduralSkyTextureData {}
            }

            // La cámara orbita alrededor de su propio nodo (no del modelo, para
            // no pelear con la rotación del cuaternión)
            Node {
                id: orbita
                PerspectiveCamera {
                    id: camara
                    z: 100
                    clipNear: 0.1
                    clipFar: 10000
                }
            }

            // Luz clave: solo define la sombra; relleno y reflejos los da el HDR
            DirectionalLight {
                eulerRotation.x: -35
                eulerRotation.y: 40
                brightness: 0.6
                castsShadow: true
                shadowFactor: 40
                shadowMapQuality: Light.ShadowMapQualityMedium
            }

            // Rejilla de fondo: se desplaza con la altitud
            Model {
                y: -15 - (root.altura * 0.5)
                z: -50
                scale: Qt.vector3d(root.escalaRejilla, root.escalaRejilla, root.escalaRejilla)
                geometry: GridGeometry {
                    horizontalLines: root.lineasRejilla
                    horizontalStep: root.pasoRejilla
                    verticalStep: root.pasoRejilla
                    verticalLines: 100
                }
                materials: [
                    DefaultMaterial {
                        diffuseColor: Theme.escenaGrid
                        lighting: DefaultMaterial.NoLighting
                        opacity: 0.2
                    }
                ]
            }

            // --- CanSat ---
            Node {
                id: modeloCanSat
                // Qt Quick 3D: X (pitch), Y (yaw), Z (roll)
                rotation: root.orientacionModelo
                // Ejes del sensor en el marco del modelo
                FlechaEje { sensor: "X"; tono: root.coloresEje["X"] }
                FlechaEje { sensor: "Y"; tono: root.coloresEje["Y"] }
                FlechaEje { sensor: "Z"; tono: root.coloresEje["Z"] }

                Node {
                    // Corrección inicial configurada en el Pre-Flight
                    eulerRotation.x: root.offsetPitch
                    eulerRotation.y: root.offsetYaw
                    eulerRotation.z: root.offsetRoll

                    RuntimeLoader {
                        id: cargador
                        source: Backend.modelUrl
                        scale: Qt.vector3d(100, 100, 100)
                        onStatusChanged: {
                            if (status === RuntimeLoader.Success) {
                                console.log("[3D] Modelo cargado.")
                                Backend.activateClosingAnimation(cargador)
                            } else if (status === RuntimeLoader.Error) {
                                console.error("[3D] ERROR al cargar el modelo:", errorString)
                            }
                        }
                    }
                }
            }
        }

        OrbitCameraController {
            anchors.fill: parent
            origin: orbita
            camera: camara
        }

        // Leyenda de los ejes del sensor
        Rectangle {
            visible: root.mostrarEjes
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.margins: 8
            width: leyenda.implicitWidth + 16
            height: leyenda.implicitHeight + 12
            radius: 7
            color: Qt.alpha(Theme.surface, 0.85)
            border.color: Theme.border
            Column {
                id: leyenda
                anchors.centerIn: parent
                spacing: 3
                CText {
                    visible: root.transformacion.det < 0 || root.conjugar || !root.transformacion.valida
                    font.pointSize: 8
                    color: root.transformacion.valida ? Theme.textMuted : Theme.danger
                    text: !root.transformacion.valida ? "Ejes repetidos: mapeo ignorado"
                          : [root.transformacion.det < 0 ? "Reflejo corregido (det = −1)" : "",
                             root.conjugar ? "Cuaternión conjugado" : ""].filter(t => t).join(" · ")
                }
                Repeater {
                    model: ["X", "Y", "Z"]
                    delegate: Row {
                        id: fila
                        required property string modelData
                        readonly property var dir: root.direccionSensor(modelData)
                        spacing: 6
                        Rectangle {
                            width: 10; height: 10; radius: 2
                            anchors.verticalCenter: parent.verticalCenter
                            color: root.coloresEje[fila.modelData]
                        }
                        CText {
                            font.pointSize: 9
                            text: "Sensor " + fila.modelData + " → "
                                  + (fila.dir ? fila.dir.nombre + (fila.dir.signo < 0 ? " (inv.)" : "") : "sin asignar")
                        }
                    }
                }
            }
        }

        MutedLabel {
            anchors.centerIn: parent
            visible: cargador.status !== RuntimeLoader.Success
            text: cargador.status === RuntimeLoader.Error
                  ? "Error al cargar el modelo 3D:\n" + cargador.errorString
                  : "Cargando modelo 3D…"
            horizontalAlignment: Text.AlignHCenter
        }
    }
}
