import QtQuick 2.15
import QtQuick.Window

// Vista de escritorios estilo GNOME (Actividades):
//  - al abrir, el escritorio actual se encoge desde pantalla completa hasta
//    una tarjeta centrada, con los escritorios vecinos asomando a los lados;
//  - arriba, una tira de miniaturas para elegir otro escritorio o crear uno;
//  - las ventanas se pueden arrastrar a otra miniatura o a otro escritorio;
//  - clic en el escritorio central, Intro o Esc: vuelve a crecer y se cierra.
//
// Pensada para ir fluida tambien con el renderizado por software (QEMU sin
// 3D): una sola animacion (progreso), el fondo se decodifica una vez a
// tamano reducido y en segundo plano, y no hay desenfoques ni sombras.
Item {
    id: vista
    anchors.fill: parent

    TitanTheme { id: theme }

    // 0 = escritorio a pantalla completa, 1 = vista abierta.
    property real progreso: 0
    property bool cerrando: false

    readonly property real anchoPantalla: Math.max(1, width)
    readonly property real altoPantalla: Math.max(1, height)
    readonly property real proporcion: anchoPantalla / altoPantalla

    // Tira de escritorios (con su nombre debajo)
    readonly property real altoMini: Math.round(Math.max(60, Math.min(112, altoPantalla * 0.105)))
    readonly property real anchoMini: Math.round(altoMini * proporcion)
    readonly property real yTira: 26
    readonly property real altoBanda: yTira + altoMini + 40

    // Zona de las ventanas: entre la banda (y su rótulo) y el buscador
    readonly property real yCentral: altoBanda + 56
    readonly property real altoCentral: Math.max(120, altoPantalla - yCentral - 86)
    readonly property real anchoCentral: Math.min(anchoPantalla - 120, altoCentral * proporcion * 1.25)
    readonly property real escalaInicial: altoPantalla / altoCentral

    readonly property string fondo: shellBackend.currentWallpaper.length > 0
                                    ? "file://" + shellBackend.currentWallpaper : ""
    readonly property size tamFondo: Qt.size(Math.round(anchoPantalla / 2), Math.round(altoPantalla / 2))

    // Ventanas que se ven: las del escritorio actual o, al buscar, las que
    // coinciden en cualquier escritorio.
    property string filtro: ""
    property int elegida: 0
    readonly property var ventanasVista: {
        windowTracker.windows
        var f = filtro.trim().toLowerCase()
        if (f === "") return ventanasDe(shellBackend.currentWorkspace)
        var todas = windowTracker.windows, r = []
        for (var i = 0; i < todas.length; ++i) {
            var t = ((todas[i].title || "") + " " + (todas[i].appId || "")).toLowerCase()
            if (t.indexOf(f) !== -1) r.push(todas[i])
        }
        return r
    }
    onVentanasVistaChanged: elegida = Math.max(0, Math.min(elegida, ventanasVista.length - 1))
    function irAVentana(v) {
        if (!v) return
        windowTracker.activateWindowById(v.id)
        cerrar()
    }
    function moverEleccion(paso) {
        var n = ventanasVista.length
        if (n > 0) elegida = Math.max(0, Math.min(n - 1, elegida + paso))
    }

    function ventanasDe(indice) {
        var todas = windowTracker.windows
        var lista = []
        for (var i = 0; i < todas.length; ++i) {
            if (todas[i].workspace === indice)
                lista.push(todas[i])
        }
        return lista
    }

    function iconoDe(appId) {
        var a = (appId || "").toLowerCase()
        if (a.indexOf("/") !== -1) return "file://" + appId
        if (a.indexOf("terminal") !== -1 || a.indexOf("kitty") !== -1 || a.indexOf("foot") !== -1) return "qrc:/icons/terminal.png"
        if (a.indexOf("finder") !== -1) return "qrc:/icons/finder.png"
        if (a.indexOf("dolphin") !== -1 || a.indexOf("pcmanfm") !== -1 || a.indexOf("nautilus") !== -1) return "qrc:/icons/files.png"
        if (a.indexOf("firefox") !== -1 || a.indexOf("browser") !== -1) return "qrc:/icons/firefox.png"
        if (a.indexOf("code") !== -1) return "qrc:/icons/vscode.png"
        if (a.indexOf("settings") !== -1) return "qrc:/icons/system.png"
        if (a.indexOf("onlyoffice") !== -1 || a.indexOf("desktopeditors") !== -1) return "qrc:/icons/onlyoffice.png"
        if (a.indexOf("calc") !== -1) return "qrc:/icons/calculator.png"
        if (a.indexOf("calendar") !== -1) return "qrc:/icons/calendar.png"
        if (a.indexOf("clock") !== -1) return "qrc:/icons/clock.png"
        if (a.indexOf("video") !== -1) return "qrc:/icons/video.png"
        if (a.indexOf("musica") !== -1 || a.indexOf("music") !== -1) return "qrc:/icons/music-app.png"
        if (a.indexOf("fotos") !== -1) return "qrc:/icons/pictures.png"
        if (a.indexOf("acerca") !== -1) return "qrc:/icons/about.png"
        if (a.indexOf("vim") !== -1) return "qrc:/icons/developer.png"
        return "qrc:/icons/apps-folder.png"
    }

    function irA(indice) {
        if (indice < 0 || indice >= shellBackend.workspaces.length) return
        if (indice !== shellBackend.currentWorkspace)
            shellBackend.switchToWorkspace(indice, false)
    }

    function abrir() {
        cerrando = false
        animSalida.stop()
        progreso = 0
        animEntrada.restart()
        vista.forceActiveFocus()
    }

    function cerrar() {
        if (cerrando || !shellBackend.workspacesVisible) return
        cerrando = true
        animEntrada.stop()
        animSalida.restart()
    }

    NumberAnimation {
        id: animEntrada
        target: vista; property: "progreso"
        to: 1; duration: 320; easing.type: Easing.OutCubic
    }
    NumberAnimation {
        id: animSalida
        target: vista; property: "progreso"
        to: 0; duration: 240; easing.type: Easing.InOutCubic
        onFinished: {
            vista.cerrando = false
            shellBackend.workspacesVisible = false
        }
    }

    Connections {
        target: shellBackend
        function onWorkspacesVisibleChanged() {
            if (shellBackend.workspacesVisible) vista.abrir()
            else { animEntrada.stop(); animSalida.stop(); vista.progreso = 0; vista.cerrando = false }
        }
        function onWorkspacesCloseRequested() { vista.cerrar() }
    }
    Component.onCompleted: if (shellBackend.workspacesVisible) abrir()

    focus: true
    Keys.onEscapePressed: cerrar()
    // El foco se pide al abrir, pero la ventana aún no se ve: se repite
    // cuando el compositor la activa, para escribir sin tener que pulsar.
    Window.onActiveChanged: if (Window.active && shellBackend.workspacesVisible) buscador.forceActiveFocus()

    // ── Fondo: el fondo de escritorio, oscurecido ───────────────────────────
    Item {
        anchors.fill: parent
        opacity: vista.progreso
        Rectangle { anchors.fill: parent; color: "#0e0f14" }
        Image {
            anchors.fill: parent
            source: vista.fondo
            sourceSize: vista.tamFondo
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: true
            smooth: true
        }
        Rectangle { anchors.fill: parent; color: Qt.rgba(0.04, 0.05, 0.08, 0.58) }
    }

    // Clic fuera de todo: cerrar. La rueda cambia de escritorio.
    MouseArea {
        anchors.fill: parent
        onClicked: vista.cerrar()
        property real acumulado: 0
        onWheel: function(rueda) {
            acumulado += rueda.angleDelta.y !== 0 ? rueda.angleDelta.y : -rueda.angleDelta.x
            if (acumulado <= -120) { acumulado = 0; vista.irA(shellBackend.currentWorkspace + 1) }
            else if (acumulado >= 120) { acumulado = 0; vista.irA(shellBackend.currentWorkspace - 1) }
        }
    }

    // ── Al abrir: el escritorio actual se encoge y se funde en la vista ─────
    Rectangle {
        id: encogido
        visible: vista.progreso < 0.999
        width: vista.anchoPantalla
        height: vista.altoPantalla
        color: "#101218"
        radius: 18 * vista.progreso
        clip: true
        opacity: 1 - vista.progreso
        scale: 1 - 0.18 * vista.progreso
        Image {
            anchors.fill: parent
            source: vista.fondo
            sourceSize: vista.tamFondo
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: true
        }
    }

    // ── Rótulo: «Escritorio 1 · 4 ventanas» ─────────────────────────────────
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: vista.altoBanda + 18
        opacity: vista.progreso
        text: {
            if (vista.filtro.trim() !== "")
                return vista.ventanasVista.length === 1 ? "1 ventana encontrada"
                                                        : vista.ventanasVista.length + " ventanas encontradas"
            var nombre = shellBackend.workspaces[shellBackend.currentWorkspace] !== undefined
                         ? shellBackend.workspaces[shellBackend.currentWorkspace]
                         : "Escritorio " + (shellBackend.currentWorkspace + 1)
            var n = vista.ventanasVista.length
            return nombre + " · " + (n === 0 ? "sin ventanas" : n === 1 ? "1 ventana" : n + " ventanas")
        }
        color: Qt.rgba(1, 1, 1, 0.85)
        font.pixelSize: 14
        font.weight: Font.Medium
    }

    // ── Ventanas: grandes, con su icono y su título ─────────────────────────
    Grid {
        id: rejilla
        readonly property int n: vista.ventanasVista.length
        columns: n <= 1 ? 1 : n <= 4 ? 2 : n <= 9 ? 3 : 4
        readonly property int filas: Math.max(1, Math.ceil(n / columns))
        spacing: 28
        readonly property real anchoCelda: Math.min(680, (vista.anchoCentral - (columns - 1) * spacing) / columns)
        readonly property real altoCelda: Math.min(anchoCelda * 0.5 + 30, (vista.altoCentral - (filas - 1) * spacing) / filas)
        x: (vista.anchoPantalla - width) / 2
        y: vista.yCentral + (vista.altoCentral - height) / 2 + 30 * (1 - vista.progreso)
        opacity: vista.progreso
        visible: opacity > 0.01

        Repeater {
            model: vista.ventanasVista

            Item {
                id: celda
                width: rejilla.anchoCelda
                height: rejilla.altoCelda
                readonly property bool esElegida: vista.elegida === index

                // Icono y título encima de la ventana
                Row {
                    id: cabecera
                    x: 2
                    width: parent.width - 4
                    height: 24
                    spacing: 8
                    Image {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 18; height: 18
                        source: vista.iconoDe(modelData.appId)
                        sourceSize: Qt.size(36, 36)
                        asynchronous: true
                        smooth: true
                        mipmap: true
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - 26
                        elide: Text.ElideRight
                        text: modelData.title || modelData.appId || "Ventana"
                        color: "#ffffff"
                        font.pixelSize: 13
                        font.weight: Font.Medium
                        style: Text.Raised
                        styleColor: Qt.rgba(0, 0, 0, 0.35)
                    }
                }

                Rectangle {
                    id: tarjeta
                    property var idVentana: modelData.id
                    y: 28
                    width: celda.width
                    height: celda.height - 28
                    radius: 12
                    color: theme.isDark ? Qt.rgba(0.12, 0.13, 0.17, 0.86) : Qt.rgba(0.96, 0.96, 0.98, 0.92)
                    border.width: celda.esElegida ? 3 : 1
                    border.color: celda.esElegida ? theme.accent : Qt.rgba(1, 1, 1, 0.16)
                    opacity: modelData.minimized ? 0.62 : 1
                    z: raton.drag.active ? 100 : 0

                    Drag.active: raton.drag.active
                    Drag.keys: ["titan-ventana"]
                    Drag.hotSpot.x: width / 2
                    Drag.hotSpot.y: height / 2

                    // Barra de la ventana con sus tres puntos
                    Rectangle {
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: tarjeta.border.width }
                        height: 22
                        radius: 10
                        color: Qt.rgba(0, 0, 0, theme.isDark ? 0.28 : 0.06)
                        Row {
                            x: 10
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 6
                            Repeater {
                                model: ["#ff5f57", "#febc2e", "#28c840"]
                                Rectangle { width: 9; height: 9; radius: 4.5; color: modelData }
                            }
                        }
                    }

                    Image {
                        anchors.centerIn: parent
                        anchors.verticalCenterOffset: 10
                        width: Math.min(96, parent.height * 0.42)
                        height: width
                        source: vista.iconoDe(modelData.appId)
                        sourceSize: Qt.size(192, 192)
                        asynchronous: true
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                        mipmap: true
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 10
                        visible: modelData.minimized || (vista.filtro.trim() !== "" && modelData.workspace !== shellBackend.currentWorkspace)
                        text: modelData.minimized ? "Minimizada"
                              : (shellBackend.workspaces[modelData.workspace] || ("Escritorio " + (modelData.workspace + 1)))
                        color: theme.isDark ? Qt.rgba(1, 1, 1, 0.6) : Qt.rgba(0, 0, 0, 0.5)
                        font.pixelSize: 11
                    }

                    MouseArea {
                        id: raton
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: drag.active ? Qt.ClosedHandCursor : Qt.PointingHandCursor
                        drag.target: tarjeta
                        drag.threshold: 8
                        onEntered: vista.elegida = index
                        onReleased: {
                            if (drag.active || tarjeta.x !== 0 || tarjeta.y !== 28) {
                                tarjeta.Drag.drop()
                                tarjeta.x = 0
                                tarjeta.y = 28
                            }
                        }
                        onClicked: vista.irAVentana(modelData)
                    }

                    // Cerrar (la elegida), en la esquina como en el diseño
                    Rectangle {
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: -11
                        width: 26; height: 26; radius: 13
                        visible: celda.esElegida && !raton.drag.active
                        color: cerrarRaton.containsMouse ? "#ff6259" : "#ff453a"
                        border.color: "#ffffff"
                        border.width: 2
                        Text { anchors.centerIn: parent; text: "✕"; color: "#ffffff"; font.pixelSize: 12; font.bold: true }
                        MouseArea {
                            id: cerrarRaton
                            anchors.fill: parent
                            anchors.margins: -4
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: windowTracker.closeWindowById(modelData.id)
                        }
                    }
                }
            }
        }
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: vista.yCentral + vista.altoCentral / 2 - 10
        visible: vista.ventanasVista.length === 0 && vista.progreso > 0.01
        opacity: vista.progreso * 0.85
        text: vista.filtro.trim() !== "" ? "Ninguna ventana coincide" : "No hay ventanas en este escritorio"
        color: "#ffffff"
        font.pixelSize: 15
        font.weight: Font.Medium
    }

    // ── Arriba: banda de cristal con los escritorios ───────────────────────
    Rectangle {
        width: parent.width
        height: vista.altoBanda
        y: -height * (1 - vista.progreso)
        opacity: vista.progreso
        color: Qt.rgba(1, 1, 1, theme.isDark ? 0.07 : 0.12)
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Qt.rgba(1, 1, 1, 0.12) }
        MouseArea { anchors.fill: parent }   // un clic en la banda no cierra la vista
    }

    Row {
        id: tira
        anchors.horizontalCenter: parent.horizontalCenter
        y: vista.yTira - vista.altoBanda * (1 - vista.progreso)
        opacity: vista.progreso
        spacing: 26

        Repeater {
            model: shellBackend.workspaces

            Column {
                id: miniCol
                spacing: 8
                readonly property bool esActual: index === shellBackend.currentWorkspace
                readonly property var ventanas: { windowTracker.windows; return vista.ventanasDe(index) }

                Item {
                    id: mini
                    width: vista.anchoMini
                    height: vista.altoMini
                    scale: miniRaton.containsMouse && !miniCol.esActual ? 1.04 : 1
                    Behavior on scale { NumberAnimation { duration: 120 } }

                    Rectangle {
                        anchors.fill: parent
                        radius: 10
                        color: "#101218"
                        clip: true
                        Image {
                            anchors.fill: parent
                            source: vista.fondo
                            sourceSize: Qt.size(vista.anchoMini * 2, vista.altoMini * 2)
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                            cache: true
                        }
                    }

                    // Iconos de las apps de ese escritorio
                    Row {
                        anchors.centerIn: parent
                        spacing: 4
                        Repeater {
                            model: Math.min(4, miniCol.ventanas.length)
                            Image {
                                width: Math.round(vista.altoMini * 0.30)
                                height: width
                                source: vista.iconoDe(miniCol.ventanas[index].appId)
                                sourceSize: Qt.size(64, 64)
                                asynchronous: true
                                smooth: true
                                mipmap: true
                            }
                        }
                    }

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: -3
                        radius: 13
                        color: "transparent"
                        border.width: miniCol.esActual || miniSoltar.containsDrag ? 3 : 1
                        border.color: miniCol.esActual || miniSoltar.containsDrag ? theme.accent : Qt.rgba(1, 1, 1, 0.22)
                    }

                    MouseArea {
                        id: miniRaton
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: { vista.irA(index); vista.filtro = ""; buscador.text = "" }
                    }

                    DropArea {
                        id: miniSoltar
                        anchors.fill: parent
                        keys: ["titan-ventana"]
                        onDropped: function(evento) {
                            windowTracker.moveWindowToWorkspace(evento.source.idVentana, index)
                            evento.accept()
                        }
                    }

                    // Quitar escritorio (no el actual, y siempre queda uno)
                    Rectangle {
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: -8
                        width: 22; height: 22; radius: 11
                        visible: (miniRaton.containsMouse || quitarRaton.containsMouse)
                                 && shellBackend.workspaces.length > 1 && !miniCol.esActual
                        color: quitarRaton.containsMouse ? "#ff453a" : Qt.rgba(0.2, 0.2, 0.24, 0.95)
                        border.color: Qt.rgba(1, 1, 1, 0.3)
                        Text { anchors.centerIn: parent; text: "✕"; color: "#ffffff"; font.pixelSize: 10 }
                        MouseArea {
                            id: quitarRaton
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: shellBackend.removeWorkspace(index)
                        }
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: modelData !== undefined && modelData !== "" ? modelData : "Escritorio " + (index + 1)
                    color: miniCol.esActual ? "#ffffff" : Qt.rgba(1, 1, 1, 0.75)
                    font.pixelSize: 13
                    font.weight: miniCol.esActual ? Font.DemiBold : Font.Normal
                }
            }
        }

        // Nuevo escritorio
        Column {
            spacing: 8
            Rectangle {
                width: vista.anchoMini
                height: vista.altoMini
                radius: 10
                color: nuevoRaton.containsMouse ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(1, 1, 1, 0.05)
                border.color: nuevoRaton.containsMouse ? theme.accent : Qt.rgba(1, 1, 1, 0.30)
                border.width: 1.5
                Text {
                    anchors.centerIn: parent
                    text: "+"
                    color: "#ffffff"
                    font.pixelSize: 30
                    font.weight: Font.Light
                }
                MouseArea {
                    id: nuevoRaton
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: shellBackend.addWorkspace()
                }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Nuevo escritorio"
                color: Qt.rgba(1, 1, 1, 0.75)
                font.pixelSize: 13
            }
        }
    }

    // ── Abajo: buscar una ventana ──────────────────────────────────────────
    Rectangle {
        id: cajaBuscar
        anchors.horizontalCenter: parent.horizontalCenter
        y: vista.altoPantalla - 64 + 40 * (1 - vista.progreso)
        opacity: vista.progreso
        width: Math.min(420, vista.anchoPantalla - 80)
        height: 42
        radius: 21
        color: Qt.rgba(0.08, 0.09, 0.12, 0.62)
        border.color: buscador.activeFocus ? Qt.rgba(1, 1, 1, 0.38) : Qt.rgba(1, 1, 1, 0.22)
        MouseArea { anchors.fill: parent; onClicked: buscador.forceActiveFocus() }

        Canvas {
            id: lupa
            x: 16
            anchors.verticalCenter: parent.verticalCenter
            width: 18; height: 18
            onPaint: {
                var c = getContext("2d")
                c.reset()
                c.strokeStyle = "#ffffff"
                c.lineWidth = 2
                c.lineCap = "round"
                c.beginPath(); c.arc(7.5, 7.5, 5.5, 0, 2 * Math.PI); c.stroke()
                c.beginPath(); c.moveTo(11.8, 11.8); c.lineTo(16, 16); c.stroke()
            }
        }
        TextInput {
            id: buscador
            anchors.left: lupa.right
            anchors.leftMargin: 12
            anchors.right: parent.right
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            color: "#ffffff"
            font.pixelSize: 14
            selectByMouse: true
            clip: true
            onTextChanged: { vista.filtro = text; vista.elegida = 0 }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: buscador.text.length === 0
                text: "Escribe para buscar una ventana"
                color: Qt.rgba(1, 1, 1, 0.62)
                font.pixelSize: 14
            }
            Keys.onEscapePressed: {
                if (text.length > 0) text = ""
                else vista.cerrar()
            }
            Keys.onReturnPressed: vista.irAVentana(vista.ventanasVista[vista.elegida])
            Keys.onEnterPressed: vista.irAVentana(vista.ventanasVista[vista.elegida])
            Keys.onPressed: function(e) {
                var ctrl = e.modifiers & Qt.ControlModifier
                if (e.key === Qt.Key_Left && (ctrl || text.length === 0)) {
                    if (ctrl) vista.irA(shellBackend.currentWorkspace - 1); else vista.moverEleccion(-1)
                    e.accepted = true
                } else if (e.key === Qt.Key_Right && (ctrl || text.length === 0)) {
                    if (ctrl) vista.irA(shellBackend.currentWorkspace + 1); else vista.moverEleccion(1)
                    e.accepted = true
                } else if (e.key === Qt.Key_Up) {
                    vista.moverEleccion(-rejilla.columns); e.accepted = true
                } else if (e.key === Qt.Key_Down) {
                    vista.moverEleccion(rejilla.columns); e.accepted = true
                } else if (e.key === Qt.Key_Tab) {
                    vista.moverEleccion(vista.elegida + 1 < vista.ventanasVista.length ? 1 : -vista.elegida); e.accepted = true
                } else if (e.key === Qt.Key_Delete && text.length === 0) {
                    var v = vista.ventanasVista[vista.elegida]
                    if (v) windowTracker.closeWindowById(v.id)
                    e.accepted = true
                }
            }
        }
    }

    // Sin barra superior en esta vista (la tapa entera): solo la hora y la
    // fecha arriba a la derecha, con el formato elegido en Ajustes > Barra.
    Column {
        id: reloj
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.topMargin: 18
        anchors.rightMargin: 28
        spacing: 2
        opacity: vista.progreso
        property date ahora: new Date()
        readonly property bool h24: { prefs.version; return prefs.b("Barra/reloj24h") }
        Timer {
            interval: 1000
            repeat: true
            running: vista.visible && vista.progreso > 0
            triggeredOnStart: true
            onTriggered: reloj.ahora = new Date()
        }
        Text {
            anchors.right: parent.right
            text: Qt.formatTime(reloj.ahora, reloj.h24 ? "HH:mm" : "h:mm AP")
            color: "#ffffff"
            font.pixelSize: 26
            font.weight: Font.DemiBold
        }
        Text {
            anchors.right: parent.right
            text: Qt.formatDate(reloj.ahora, "dddd, d 'de' MMMM")
            color: Qt.rgba(1, 1, 1, 0.7)
            font.pixelSize: 12
        }
    }
}
