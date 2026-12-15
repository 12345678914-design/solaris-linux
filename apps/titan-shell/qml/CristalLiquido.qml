import QtQuick
import QtQuick.Window

// Cristal líquido en forma de gota (escritorio «islas»). Dibuja hasta tres
// formas redondeadas que se unen con un cuello cuando están cerca, con la
// refracción del fondo de pantalla en el borde y el brillo de arriba.
// Shader: shaders/cristal.frag. Sin GPU (backend por software) o en «equipo
// ligero» se queda en GlassPanel, el vidrio de siempre.
//
// Uso: rellenar el item y dar las formas en coordenadas del propio item:
//   CristalLiquido { anchors.fill: parent; formas: [Qt.rect(0,0,64,64), ...]; radios: [32, 26, 26] }
Item {
    id: cl

    property var formas: [Qt.rect(0, 0, width, height)]
    property var radios: [height / 2, height / 2, height / 2]
    property real union_: 12             // suavidad del cuello entre gotas (px)
    property real refraccion: 22
    property real bisel: 18
    property real brillo: 1.0
    property bool oscuro: true
    property color tinte: oscuro ? Qt.rgba(0.08, 0.09, 0.12, 0.30) : Qt.rgba(1, 1, 1, 0.26)

    // Fondo de pantalla y posición en la pantalla (para la refracción)
    property string wallpaper: shellBackend.currentWallpaper ? shellBackend.currentWallpaper : ""
    property real origenX: 0
    property real origenY: 0
    readonly property real anchoPantalla: Screen.width > 0 ? Screen.width : 1920
    readonly property real altoPantalla: Screen.height > 0 ? Screen.height : 1080

    readonly property bool conEfectos: { prefs.version; return !prefs.b("Rendimiento/ligero") }
    readonly property bool conShader: conEfectos && GraphicsInfo.api !== GraphicsInfo.Software
    // Wayfire ya desenfoca lo que hay detrás (ventanas incluidas): entonces no
    // se pinta el fondo falso, solo el tinte y la luz del borde
    readonly property bool realBlur: (typeof compositorBlur !== "undefined") && compositorBlur

    function _f(i) { return i < formas.length ? formas[i] : Qt.rect(0, 0, 0, 0) }
    function _r(i) { return i < radios.length ? radios[i] : 0 }

    // Fondo reducido (el desenfoque sale de ampliarlo): solo si hace falta
    Image {
        id: imagenFondo
        visible: false
        width: cl.anchoPantalla
        height: cl.altoPantalla
        source: cl.conShader && !cl.realBlur && cl.wallpaper !== ""
                ? (cl.wallpaper.indexOf("://") !== -1 ? cl.wallpaper : "file://" + cl.wallpaper) : ""
        sourceSize: Qt.size(160, 90)
        fillMode: Image.PreserveAspectCrop
        smooth: true
        asynchronous: true
    }
    ShaderEffectSource {
        id: texturaFondo
        sourceItem: imagenFondo
        hideSource: true
        textureSize: Qt.size(160, 90)
        smooth: true
        live: false
        visible: false
        Connections {
            target: imagenFondo
            function onStatusChanged() { if (imagenFondo.status === Image.Ready) texturaFondo.scheduleUpdate() }
        }
    }

    // Sombra suave debajo de cada gota
    Repeater {
        model: cl.conShader ? cl.formas.length : 0
        Rectangle {
            readonly property rect f: cl._f(index)
            x: f.x - 1; y: f.y + 5; width: f.width + 2; height: f.height + 2
            radius: Math.min(cl._r(index), height / 2) + 1
            color: Qt.rgba(0, 0, 0, cl.oscuro ? 0.22 : 0.12)
            visible: f.width > 0
        }
    }

    ShaderEffect {
        anchors.fill: parent
        visible: cl.conShader
        property size tam: Qt.size(width, height)
        property rect forma0: cl._f(0)
        property rect forma1: cl._f(1)
        property rect forma2: cl._f(2)
        property vector4d radios: Qt.vector4d(cl._r(0), cl._r(1), cl._r(2), cl.union_)
        property real numFormas: Math.min(3, cl.formas.length)
        property point origen: Qt.point(cl.origenX, cl.origenY)
        property size pantalla: Qt.size(cl.anchoPantalla, cl.altoPantalla)
        property real refraccion: cl.refraccion
        property real bisel: cl.bisel
        property color tinte: cl.tinte
        property real conFondo: (!cl.realBlur && imagenFondo.status === Image.Ready) ? 1 : 0
        property real brillo: cl.brillo
        property variant fondo: texturaFondo
        fragmentShader: "qrc:/shaders/cristal.frag.qsb"
    }

    // Sin shader: el vidrio de siempre, una pieza por forma
    Repeater {
        model: cl.conShader ? 0 : cl.formas.length
        GlassPanel {
            readonly property rect f: cl._f(index)
            x: f.x; y: f.y; width: f.width; height: f.height
            radius: Math.min(cl._r(index), height / 2)
            tint: cl.oscuro ? Qt.rgba(0.12, 0.13, 0.18, 0.80) : Qt.rgba(0.96, 0.96, 0.98, 0.80)
            dark: cl.oscuro
            wallpaper: cl.wallpaper
            originX: cl.origenX + f.x
            originY: cl.origenY + f.y
            sceneWidth: cl.anchoPantalla
            sceneHeight: cl.altoPantalla
        }
    }
}
