import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Window 2.15

// Shell raíz: QtObject invisible que instancia las ventanas del sistema
// Esto asegura que las ventanas sean root objects del engine y
// que main.cpp las encuentre correctamente via engine.rootObjects()
QtObject {
    id: shellRoot

    // 1. Barra de menús superior estilo macOS (TopBar / Menu Bar)
    property var topBarWin: Window {
        objectName: "topBarWindow"
        visible: false
        width: Screen.width
        height: 28
        color: "transparent"
        flags: Qt.FramelessWindowHint

        TopBar {
            id: topBar
            anchors.fill: parent
        }
    }

    // 2. Dock flotante estilo macOS centrado en la parte inferior (LayerOverlay)
    property var dockWin: Window {
        objectName: "dockWindow"
        visible: false
        width: Screen.width
        height: 320
        color: "transparent"
        flags: Qt.FramelessWindowHint

        Dock {
            id: dock
            anchors.fill: parent
        }
    }

    // 2b. Escritorio «islas» (cristal líquido): Buscar y avisos a la izquierda,
    // bandeja, panel de control, reloj y mostrar escritorio a la derecha
    property var islasWin: Window {
        objectName: "islasWindow"
        visible: false
        width: Screen.width
        height: 300
        color: "transparent"
        flags: Qt.FramelessWindowHint

        Islas { id: islas }
    }

    // 2c. Desglose del ⌃ de las islas (apps en segundo plano y sus menús):
    // pantalla completa para que un clic fuera o Esc lo cierren
    property var bandejaWin: Window {
        objectName: "bandejaWindow"
        visible: false
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint

        BandejaEmergente { chevronX: islas.chevronCentroX }
    }

    // 3. Lanzador Launchpad / Spotlight sobre capa Overlay translúcida
    property var launcherWin: Window {
        objectName: "launcherWindow"
        visible: false
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint

        // Backdrop neutro casi transparente (sin color oscuro opaco)
        Rectangle {
            anchors.fill: parent
            color: Qt.rgba(0, 0, 0, 0.04)
            opacity: shellBackend.launcherVisible ? 1.0 : 0.0
            Behavior on opacity { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }

            MouseArea {
                anchors.fill: parent
                onClicked: shellBackend.closeLauncher()
            }
        }

        Launcher {
            id: launcher
            anchors.centerIn: parent
            visible: shellBackend.launcherVisible
        }

        Item {
            focus: true
            Keys.onEscapePressed: shellBackend.closeLauncher()
        }
    }

    // 4. Iconos del escritorio (posicionamiento libre con drag & drop)
    property var desktopWin: Window {
        objectName: "desktopIconsWindow"
        visible: false
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint

        DesktopIcons {
            anchors.fill: parent
        }
    }

    // 5. Selector de Fondos de Pantalla (Ctrl+W / Mod+W)
    property var wallpaperWin: Window {
        objectName: "wallpaperPickerWindow"
        visible: false
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint

        // Backdrop tenue
        Rectangle {
            anchors.fill: parent
            color: Qt.rgba(0, 0, 0, 0.22)
            opacity: shellBackend.wallpaperPickerVisible ? 1.0 : 0.0
            Behavior on opacity { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }

            MouseArea {
                anchors.fill: parent
                onClicked: shellBackend.closeWallpaperPicker()
            }
        }

        WallpaperPicker {
            anchors.centerIn: parent
            visible: shellBackend.wallpaperPickerVisible
            scale: shellBackend.wallpaperPickerVisible ? 1.0 : 0.92
            opacity: shellBackend.wallpaperPickerVisible ? 1.0 : 0.0
            Behavior on scale { NumberAnimation { duration: 240; easing.type: Easing.OutBack; easing.overshoot: 1.06 } }
            Behavior on opacity { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }
        }
    }

    // 6. Alerta de Batería Baja a pantalla completa oscurecida
    property var lowBatteryWin: Window {
        objectName: "lowBatteryWindow"
        visible: false
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint

        Rectangle {
            anchors.fill: parent
            color: Qt.rgba(0, 0, 0, 0.78)
            opacity: shellBackend.lowBatteryAlert ? 1.0 : 0.0
            Behavior on opacity { NumberAnimation { duration: 250; easing.type: Easing.OutCubic } }

            Rectangle {
                anchors.centerIn: parent
                width: 440
                height: 240
                radius: 20
                color: Qt.rgba(0.12, 0.13, 0.17, 0.96)
                border.color: Qt.rgba(1, 1, 1, 0.22)
                border.width: 1

                Column {
                    anchors.centerIn: parent
                    spacing: 14
                    width: parent.width - 40

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "🪫"
                        font.pixelSize: 42
                    }

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "Batería baja, por favor conectar"
                        color: "#ffffff"
                        font.pixelSize: 17
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                    }

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "El nivel de carga es inferior al 10%. Conecta el equipo a una fuente de alimentación."
                        color: Qt.rgba(1, 1, 1, 0.70)
                        font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        width: parent.width
                    }

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 110
                        height: 32
                        radius: 8
                        color: (typeof titanThemeManager !== "undefined" ? titanThemeManager.accent : "#0071e3")

                        Text {
                            anchors.centerIn: parent
                            text: "Entendido"
                            color: "#ffffff"
                            font.pixelSize: 12
                            font.bold: true
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: shellBackend.dismissBatteryAlert()
                        }
                    }
                }
            }
        }
    }

    // 8. Centro de Control en ventana Overlay independiente (evita clipping de la TopBar)
    property var controlCenterWin: Window {
        objectName: "controlCenterWindow"
        visible: false
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint

        MouseArea {
            anchors.fill: parent
            onClicked: shellBackend.closeControlCenter()
        }

        // Con islas: gota de cristal que baja hasta Wi-Fi/Bluetooth/batería
        GotaEmergente {
            panel: controlCenter
            visible: controlCenter.desdeAbajo && controlCenter.visible && controlCenter.opacity > 0.01
            talloX: controlCenter.width - 165
        }
        ControlCenter {
            id: controlCenter
            readonly property bool desdeAbajo: { prefs.version; return prefs.b("Escritorio/islas") }
            sinFondo: desdeAbajo
            anchors.top: desdeAbajo ? undefined : parent.top
            anchors.bottom: desdeAbajo ? parent.bottom : undefined
            anchors.topMargin: 34
            anchors.bottomMargin: { prefs.version; return Math.max(28, Math.min(64, prefs.i("Dock/tamano"))) + 22 + 8 + 14 }
            anchors.right: parent.right
            anchors.rightMargin: desdeAbajo ? 14 : 12
            visible: shellBackend.controlCenterVisible
            scale: shellBackend.controlCenterVisible ? 1.0 : 0.94
            opacity: shellBackend.controlCenterVisible ? 1.0 : 0.0
            transformOrigin: desdeAbajo ? Item.BottomRight : Item.TopRight

            Behavior on scale { NumberAnimation { duration: 180; easing.type: Easing.OutBack; easing.overshoot: 1.05 } }
            Behavior on opacity { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
        }

        Item {
            focus: true
            Keys.onEscapePressed: shellBackend.closeControlCenter()
        }
    }

    // 9. Centro de Notificaciones en ventana Overlay independiente
    property var notificationCenterWin: Window {
        objectName: "notificationCenterWindow"
        visible: false
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint

        MouseArea {
            anchors.fill: parent
            onClicked: shellBackend.closeNotificationCenter()
        }

        GotaEmergente {
            panel: notifCenter
            visible: notifCenter.desdeAbajo && notifCenter.visible && notifCenter.opacity > 0.01
            talloX: { prefs.version; return 210 + 10 + (Math.max(28, Math.min(64, prefs.i("Dock/tamano"))) + 22) / 2 }
        }
        NotificationCenter {
            id: notifCenter
            // Con islas, sale de la campana de abajo a la izquierda
            readonly property bool desdeAbajo: { prefs.version; return prefs.b("Escritorio/islas") }
            sinFondo: desdeAbajo
            anchors.top: desdeAbajo ? undefined : parent.top
            anchors.bottom: desdeAbajo ? parent.bottom : undefined
            anchors.topMargin: 34
            anchors.bottomMargin: { prefs.version; return Math.max(28, Math.min(64, prefs.i("Dock/tamano"))) + 22 + 8 + 14 }
            anchors.right: desdeAbajo ? undefined : parent.right
            anchors.left: desdeAbajo ? parent.left : undefined
            anchors.rightMargin: 12
            anchors.leftMargin: 14
            visible: shellBackend.notificationCenterVisible
            scale: shellBackend.notificationCenterVisible ? 1.0 : 0.94
            opacity: shellBackend.notificationCenterVisible ? 1.0 : 0.0
            transformOrigin: desdeAbajo ? Item.BottomLeft : Item.TopRight

            Behavior on scale { NumberAnimation { duration: 180; easing.type: Easing.OutBack; easing.overshoot: 1.05 } }
            Behavior on opacity { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
        }

        Item {
            focus: true
            Keys.onEscapePressed: shellBackend.closeNotificationCenter()
        }
    }

    // 10. Isla Dinámica (Notificación emergente en la parte superior)
    property var dynamicIslandWin: Window {
        objectName: "dynamicIslandWindow"
        visible: false
        id: ventanaIsla
        // Del tamaño de la isla, para no tapar ni robar clics a las ventanas
        // de debajo. Antes seguía cada fotograma de la animación (unos 60
        // cambios de tamaño de la superficie Wayland por transición): ahora
        // crece de una vez al tamaño final y solo encoge cuando la animación
        // ha terminado. (Una máscara de entrada con ventana fija no sirve:
        // su commit a mitad de animación deja a Qt sin frame callback.)
        property real anchoV: 40
        property real altoV: 28
        width: anchoV
        height: altoV
        color: "transparent"
        flags: Qt.FramelessWindowHint

        function ajustar() {
            var w = Math.ceil(Math.max(isla.anchoObjetivo, isla.width)) + 16
            var h = Math.ceil(Math.max(isla.altoObjetivo, isla.height)) + 8
            var quieta = Math.abs(isla.width - isla.anchoObjetivo) < 1 && Math.abs(isla.height - isla.altoObjetivo) < 1
            if (w > anchoV || quieta) anchoV = Math.max(40, w)
            if (h > altoV || quieta) altoV = Math.max(28, h)
        }
        Connections {
            target: isla
            function onAnchoObjetivoChanged() { ventanaIsla.ajustar() }
            function onAltoObjetivoChanged() { ventanaIsla.ajustar() }
            function onWidthChanged() { ventanaIsla.ajustar() }
            function onHeightChanged() { ventanaIsla.ajustar() }
        }

        // Sobre la barra superior (28 px): en reposo cabe dentro de ella.
        DynamicIsland {
            id: isla
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 2
        }
    }

    // Alt+Tab: a qué app se cambia (CambiadorVentanas.qml)
    // Indicador "abriendo…" junto al puntero para las apps que no están en el
    // Dock (ColaApps lo enseña, lo mueve y lo quita al salir la ventana).
    property var cursorWin: Window {
        objectName: "cursorWindow"
        visible: false
        width: 34
        height: 34
        color: "transparent"
        flags: Qt.FramelessWindowHint | Qt.WindowTransparentForInput
        Item {
            anchors.fill: parent
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: Qt.rgba(0.08, 0.08, 0.10, 0.72)
            }
            Image {
                anchors.centerIn: parent
                width: 18
                height: 18
                sourceSize: Qt.size(36, 36)
                fillMode: Image.PreserveAspectFit
                smooth: true
                source: {
                    var ic = colaApps.icono
                    if (!ic) return ""
                    if (ic.charAt(0) === "/") return "file://" + ic
                    return (ic.indexOf("://") !== -1 || ic.indexOf("qrc:") === 0) ? ic : ""
                }
            }
            // Arco que gira (RotationAnimator va en el hilo de dibujo: barato)
            Canvas {
                id: arco
                anchors.fill: parent
                anchors.margins: 2
                onPaint: {
                    var c = getContext("2d")
                    c.reset()
                    c.lineWidth = 2.5
                    c.lineCap = "round"
                    c.strokeStyle = "#ffffff"
                    c.beginPath()
                    c.arc(width / 2, height / 2, width / 2 - 2, 0, Math.PI * 1.4)
                    c.stroke()
                }
                RotationAnimator on rotation {
                    from: 0; to: 360
                    duration: 900
                    loops: Animation.Infinite
                    running: shellRoot.cursorWin.visible
                }
            }
        }
    }

    property var cambiadorWin: Window {
        objectName: "cambiadorWindow"
        visible: false
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint
        onActiveChanged: if (active) cambiadorVentanas.conTeclado = true
        CambiadorVentanas { id: cambiadorVentanas }
    }

    // Ctrl+Alt+Supr, Win+V (portapapeles), Win+. (emojis), Win+F1 (atajos)
    property var panelSistemaWin: Window {
        objectName: "panelSistemaWindow"
        visible: false
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint
        PanelSistema { }
    }

    // Calendario del mes: se abre al pulsar la fecha de la barra
    property var calendarioWin: Window {
        objectName: "calendarioWindow"
        visible: false
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint

        MouseArea {
            anchors.fill: parent
            onClicked: shellBackend.closeCalendario()
        }
        GotaEmergente {
            panel: calendario
            visible: calendario.desdeAbajo && calendario.visible && calendario.opacity > 0.01
            talloX: calendario.width - 68
        }
        Calendario {
            id: calendario
            readonly property bool desdeAbajo: { prefs.version; return prefs.b("Escritorio/islas") }
            sinFondo: desdeAbajo
            anchors.top: desdeAbajo ? undefined : parent.top
            anchors.bottom: desdeAbajo ? parent.bottom : undefined
            anchors.topMargin: 34
            anchors.bottomMargin: { prefs.version; return Math.max(28, Math.min(64, prefs.i("Dock/tamano"))) + 22 + 8 + 14 }
            anchors.right: parent.right
            anchors.rightMargin: desdeAbajo ? 14 : 12
            abierto: shellBackend.calendarioVisible
        }
        Item {
            focus: true
            Keys.onEscapePressed: shellBackend.closeCalendario()
        }
    }

    // Esquina inferior derecha: dejar el ratón 2 s abre los escritorios.
    // Un cuarto de círculo crece mientras tanto, para que se vea que va a pasar.
    property var esquinaWin: Window {
        objectName: "esquinaWindow"
        visible: false
        width: 16
        height: 16
        color: "transparent"
        flags: Qt.FramelessWindowHint

        MouseArea {
            id: zonaEsquina
            anchors.fill: parent
            hoverEnabled: true
            property real progreso: 0
            onContainsMouseChanged: {
                if (containsMouse) { animEsquina.restart() }
                else { animEsquina.stop(); progreso = 0 }
            }
            NumberAnimation {
                id: animEsquina
                target: zonaEsquina; property: "progreso"
                from: 0; to: 1; duration: 2000
                onFinished: if (zonaEsquina.containsMouse) {
                    zonaEsquina.progreso = 0
                    shellBackend.workspacesVisible = true
                }
            }
            onProgresoChanged: dibujo.requestPaint()
            Canvas {
                id: dibujo
                anchors.fill: parent
                onPaint: {
                    var ctx = getContext("2d")
                    ctx.reset()
                    if (zonaEsquina.progreso <= 0) return
                    ctx.fillStyle = Qt.rgba(0.04, 0.52, 1.0, 0.25 + 0.5 * zonaEsquina.progreso)
                    ctx.beginPath()
                    ctx.moveTo(width, height)
                    ctx.arc(width, height, width * zonaEsquina.progreso, Math.PI, Math.PI * 1.5)
                    ctx.closePath()
                    ctx.fill()
                }
            }
        }
    }

    // 11. Sistema de Escritorios / Mission Control (esquina inferior derecha)
    property var workspacesWin: Window {
        objectName: "workspacesWindow"
        visible: false
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint

        WorkspacesView {
            anchors.fill: parent
        }
    }

    // 11b. Asistente de acople: al acoplar una ventana, las demás para el hueco
    property var asistenteAcopleWin: Window {
        objectName: "asistenteAcopleWindow"
        visible: false
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint

        AsistenteAcople {
            anchors.fill: parent
        }
    }

    // 12. Animación Cinematográfica de Arranque (BootSplash: Logo centrado -> desliza a izquierda + Nombre Inti OS)
    property var bootSplashWin: Window {
        objectName: "bootSplashWindow"
        visible: shellBackend.bootSplashActive
        width: Screen.width
        height: Screen.height
        color: "#000000"
        flags: Qt.FramelessWindowHint

        BootSplash {
            anchors.fill: parent
        }
    }

    // 13. Pantalla de Bloqueo (Lock Screen: Mod + L en Live, o pantalla inicial en Instalado)
    property var lockScreenWin: Window {
        objectName: "lockScreenWindow"
        visible: shellBackend.lockScreenActive && shellBackend.bootSplashFinished
        width: Screen.width
        height: Screen.height
        color: "transparent"
        flags: Qt.FramelessWindowHint

        LockScreen {
            anchors.fill: parent
        }
    }
}
