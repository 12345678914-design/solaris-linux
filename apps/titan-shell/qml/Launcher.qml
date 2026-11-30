import QtQuick
import QtQuick.Controls
import QtQuick.Window
import QtQuick.Effects   // MultiEffect (Qt 6.5+), solo para recortar esquinas

Item {
    id: launcher
    // Diseño «Amanecer» (disenos/menu-inicio/07-amanecer.png): franja cálida
    // con el sol, el saludo y la energía; a la derecha apps, carpetas y
    // «Seguir donde lo dejaste».
    width: 880
    height: 600

    // ---------- Estado ----------
    readonly property real panelRadius: 24
    readonly property int columns: 6
    readonly property real anchoFranja: 256
    readonly property real margenDer: anchoFranja + 22
    // Inicio (apps destacadas, carpetas y recientes) o la lista completa
    property bool vistaTodas: false
    readonly property bool enInicio: !vistaTodas && searchField.text.length === 0
    property var carpetas: []
    property var recientes: []
    // Las que se ven en «Tus apps» (orden del diseño; luego el resto)
    readonly property var preferidas: ["titan-finder", "firefox", "titan-settings", "titan-terminal",
        "onlyoffice", "discover", "titan-musica", "titan-fotos", "titan-video", "titan-calendar",
        "titan-calc", "titan-clock"]
    readonly property var inicioApps: {
        var todas = launcherBackend.apps || [], r = [], usadas = {}
        function clave(a) { return ((a.exec || "") + " " + (a.icon || "") + " " + (a.desktop || "")).toLowerCase() }
        for (var p = 0; p < preferidas.length && r.length < 12; ++p)
            for (var i = 0; i < todas.length; ++i)
                if (!usadas[i] && clave(todas[i]).indexOf(preferidas[p]) !== -1) { usadas[i] = true; r.push(todas[i]); break }
        for (var j = 0; j < todas.length && r.length < 12; ++j)
            if (!usadas[j]) { usadas[j] = true; r.push(todas[j]) }
        return r
    }
    // Nombre para el saludo: el nombre de pila de la cuenta
    readonly property string nombre: {
        var n = (shellBackend.userDisplayName || shellBackend.userName || "").trim()
        return n.split(" ")[0]
    }
    readonly property int cuentaVista: enInicio ? inicioApps.length : appGrid.count
    function appVista(i) { return enInicio ? inicioApps[i] : launcherBackend.apps[i] }
    readonly property bool open: shellBackend.launcherVisible
    property int selectedIndex: -1
    property string pendingPower: ""          // "", "reboot" o "poweroff"

    // Refleja el fondo de pantalla ACTUAL (ver GlassPanel.qml): se decodifica en minúscula y se
    // amplía, así que no hace falta pre-desenfocar nada ni usar blur en vivo.
    readonly property string wallpaperPath: shellBackend.currentWallpaper ? shellBackend.currentWallpaper : ""
    readonly property bool hasGlass: wallpaperPath !== ""


    TitanTheme { id: titanTheme }   // una sola instancia

    // Posición en pantalla para alinear el wallpaper borroso
    property real glassOriginX: 0
    property real glassOriginY: 0
    function updateOrigin() {
        if (!launcher) return
        var p = launcher.mapToGlobal(0, 0)
        var vx = (typeof Screen !== "undefined" && typeof Screen.virtualX !== "undefined") ? Screen.virtualX : 0
        var vy = (typeof Screen !== "undefined" && typeof Screen.virtualY !== "undefined") ? Screen.virtualY : 0
        glassOriginX = p.x - vx
        glassOriginY = p.y - vy
    }

    // ---------- Iconos (tabla en vez de cadena de if) ----------
    readonly property string fallbackIcon: "qrc:/icons/system.png"
    readonly property var iconMap: ({
        "folder": "qrc:/icons/finder.png",
        "titan-finder": "qrc:/icons/finder.png",
        "utilities-terminal": "qrc:/icons/terminal.png",
        "terminal": "qrc:/icons/terminal.png",
        "titan-terminal": "qrc:/icons/terminal.png",
        "system-file-manager": "qrc:/icons/files.png",
        "pcmanfm-qt": "qrc:/icons/files.png",
        "files": "qrc:/icons/files.png",
        "help-about": "qrc:/icons/about.png",
        "titan-acerca": "qrc:/icons/about.png",
        "firefox": "qrc:/icons/firefox.png",
        "safari": "qrc:/icons/firefox.png",
        "vscode": "qrc:/icons/vscode.png",
        "code": "qrc:/icons/vscode.png",
        "system": "qrc:/icons/system.png",
        "titan-settings": "qrc:/icons/system.png",
        "onlyoffice": "qrc:/icons/onlyoffice.png",
        "onlyoffice-desktopeditors": "qrc:/icons/onlyoffice.png",
        "developer": "qrc:/icons/developer.png",
        "vim": "qrc:/icons/developer.png",
        "calculator": "qrc:/icons/calculator.png",
        "titan-calc": "qrc:/icons/calculator.png",
        "calendar": "qrc:/icons/calendar.png",
        "titan-calendar": "qrc:/icons/calendar.png",
        "clock": "qrc:/icons/clock.png",
        "titan-clock": "qrc:/icons/clock.png",
        "video": "qrc:/icons/video.png",
        "titan-video": "qrc:/icons/video.png",
        "music": "qrc:/icons/music-app.png",
        "titan-musica": "qrc:/icons/music-app.png",
        "pictures": "qrc:/icons/pictures.png",
        "titan-fotos": "qrc:/icons/pictures.png"
    })
    function iconFor(ic) {
        if (!ic) return fallbackIcon
        if (ic.indexOf("/") !== -1) return ic
        return iconMap[ic] ? iconMap[ic] : fallbackIcon
    }

    // ---------- Menú del clic derecho de cada app ----------
    property var menuApp: null          // la app del menú abierto
    property var menuOpciones: ({ acciones: [], desinstalable: false, motivo: "" })
    property real menuX: 0
    property real menuY: 0
    property bool propsVisible: false
    property var propsLista: []
    property bool confirmarQuitar: false
    property var appQuitar: null
    property string aviso: ""

    function abrirMenu(app, celda, x, y) {
        if (!app) return
        var p = celda.mapToItem(launcher, x, y)
        menuOpciones = launcherBackend.opcionesApp(app.desktop || "")
        menuX = p.x
        menuY = p.y
        menuApp = app
    }
    function cerrarMenus() {
        menuApp = null
        propsVisible = false
        confirmarQuitar = false
    }
    // Junto al puntero; si no cabe, hacia el otro lado (como Windows)
    function posMenu(p, tam, total) {
        var m = 8
        var q = p + tam + m <= total ? p : p - tam
        return Math.max(m, Math.min(q, total - tam - m))
    }
    function avisar(t) { aviso = t; avisoTimer.restart() }
    function opcionesMenu() {
        var app = menuApp
        if (!app) return []
        var o = [{ t: "Abrir", a: function () { launcher.launchApp(app) } }]
        var acc = menuOpciones.acciones || []
        for (var i = 0; i < acc.length; ++i) {
            (function (id, t) {
                o.push({ t: t, a: function () {
                    launcherBackend.lanzarAccion(app.desktop, id, launcher.iconFor(app.icon))
                    shellBackend.closeLauncher()
                } })
            })(acc[i].id, acc[i].t)
        }
        o.push({ sep: true })
        if (app.desktop) {
            o.push({ t: "Enviar al escritorio", a: function () { launcher.avisar(launcherBackend.enviarAlEscritorio(app.desktop)) } })
            o.push({ t: "Propiedades", a: function () {
                launcher.propsLista = launcherBackend.propiedadesApp(app.desktop)
                launcher.propsVisible = true
            } })
            o.push({ sep: true })
        }
        o.push({ t: "Desinstalar", peligro: true, off: !menuOpciones.desinstalable, nota: menuOpciones.motivo || "",
                 a: function () { launcher.appQuitar = app; launcher.confirmarQuitar = true } })
        return o
    }

    Connections {
        target: launcherBackend
        function onDesinstalacionTerminada(nombre, ok, mensaje) {
            if (mensaje !== "Cancelado") shellBackend.notify(ok ? "Desinstalado" : "No se ha desinstalado", mensaje)
        }
    }

    // ---------- Acciones ----------
    function launchApp(app) {
        if (!app) return
        // Rebota en el Dock si está allí; si no, indicador junto al puntero
        var enDock = dockModel.setAppLaunching(app.exec, app.exec, app.name, app.icon)
        launcherBackend.launch(app.exec, enDock, launcher.iconFor(app.icon))
        shellBackend.closeLauncher()
    }

    // Intro: la app elegida; si no hay apps, el primer ajuste o archivo
    function abrirPrimero() {
        if (cuentaVista > 0 && selectedIndex >= 0) launchApp(appVista(selectedIndex))
        else if (launcherBackend.ajustes.length > 0) abrirAjuste(launcherBackend.ajustes[0])
        else if (launcherBackend.archivos.length > 0) abrirArchivo(launcherBackend.archivos[0])
    }
    function abrirAjuste(a) { shellBackend.openSettings(a.seccion) }
    function abrirArchivo(f) {
        desktopBackend.openItem(f.ruta)
        shellBackend.closeLauncher()
    }

    function moveSelection(delta) {
        var n = cuentaVista
        if (n <= 0) return
        if (selectedIndex < 0) { selectedIndex = 0; return }
        var t = selectedIndex + delta
        if (t < 0) return
        if (t > n - 1) {
            // Bajar desde una fila completa hacia una última fila incompleta
            if (Math.floor(selectedIndex / columns) < Math.floor((n - 1) / columns)) t = n - 1
            else return
        }
        selectedIndex = t
    }

    function elegirCategoria(id) {
        vistaTodas = true
        launcherBackend.categoria = id
        selectedIndex = appGrid.count > 0 ? 0 : -1
        appGrid.positionViewAtBeginning()
        searchField.forceActiveFocus()
    }

    // Tab / Mayús+Tab: siguiente / anterior categoría
    function cambiarCategoria(paso) {
        var c = launcherBackend.categorias, n = c.length
        if (n === 0) return
        if (!vistaTodas) { elegirCategoria(launcherBackend.categoria); return }
        var i = 0
        for (var k = 0; k < n; ++k) if (c[k].id === launcherBackend.categoria) i = k
        elegirCategoria(c[(i + paso + n) % n].id)
    }

    function resetState() {
        launcherBackend.categoria = "todas"
        vistaTodas = false
        searchField.text = ""
        carpetas = launcherBackend.carpetasInicio()
        recientes = launcherBackend.archivosRecientes(3)
        reloj.ahora = new Date()
        pendingPower = ""
        selectedIndex = appGrid.count > 0 ? 0 : -1
        searchField.forceActiveFocus()
    }

    function runPower(kind) {
        pendingPower = ""
        shellBackend.closeLauncher()
        if (kind === "poweroff") shellBackend.powerOff()
        else if (kind === "reboot") shellBackend.reboot()
    }

    function cancelPower() { pendingPower = "" }
    function launcherBackendCategoriaInicio() { launcherBackend.categoria = "todas"; selectedIndex = cuentaVista > 0 ? 0 : -1 }

    onSelectedIndexChanged: {
        if (selectedIndex >= 0 && !enInicio) appGrid.positionViewAtIndex(selectedIndex, GridView.Contain)
    }

    onPendingPowerChanged: {
        if (pendingPower !== "") Qt.callLater(function() { confirmCard.forceActiveFocus() })
        else searchField.forceActiveFocus()
    }

    onEnInicioChanged: selectedIndex = cuentaVista > 0 ? 0 : -1
    onOpenChanged: {
        if (!open) cerrarMenus()
        if (open) {
            resetState()
            Qt.callLater(updateOrigin)
        }
    }

    Component.onCompleted: {
        resetState()
        Qt.callLater(updateOrigin)
    }

    // Entrada / salida suave, guiada por el estado real del lanzador
    opacity: open ? 1.0 : 0.0
    scale: open ? 1.0 : 0.94
    visible: open || opacity > 0.01
    Behavior on opacity { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }
    Behavior on scale   { NumberAnimation { duration: 240; easing.type: Easing.OutCubic } }

    // ---------- Componentes reutilizables ----------

    // Celda de aplicación (rejilla y recientes)
    component AppCell: Item {
        id: cell
        property string appName: ""
        property string iconSource: ""
        property bool selected: false
        property color textColor: "white"
        property color hoverColor: Qt.rgba(1, 1, 1, 0.12)
        property color ringColor: Qt.rgba(1, 1, 1, 0.3)
        signal clicked()
        signal entered()
        signal exited()
        signal menuPedido(real x, real y)   // clic derecho (en coordenadas de la celda)

        Rectangle {
            anchors.fill: parent
            anchors.margins: 4
            radius: 14
            color: cell.selected ? cell.hoverColor : "transparent"
            border.color: cell.selected ? cell.ringColor : "transparent"
            border.width: 1
            Behavior on color { ColorAnimation { duration: 120 } }
        }

        // Arriba fijo: con nombres de dos líneas los iconos no se desalinean
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 10
            spacing: 7

            Item {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 48
                height: 48
                scale: cell.selected ? 1.08 : 1.0
                Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }

                Image {
                    anchors.fill: parent
                    sourceSize: Qt.size(80, 80)
                    asynchronous: true
                    cache: true
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    mipmap: true
                    source: cell.iconSource
                }
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: cell.appName
                color: cell.textColor
                font.pixelSize: 11
                font.weight: Font.Medium
                width: cell.width - 16
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                maximumLineCount: 2
                wrapMode: Text.Wrap
            }
        }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onEntered: cell.entered()
            onExited: cell.exited()
            onClicked: (mouse) => {
                if (mouse.button === Qt.RightButton) cell.menuPedido(mouse.x, mouse.y)
                else cell.clicked()
            }
            onPressAndHold: (mouse) => cell.menuPedido(mouse.x, mouse.y)
        }
    }

    // Iconos de energía dibujados (sin emojis), 16x16
    function dibujarEnergia(c, kind, color) {
        c.reset()
        c.strokeStyle = color
        c.fillStyle = color
        c.lineWidth = 1.7
        c.lineCap = "round"
        c.lineJoin = "round"
        if (kind === "power") {
            c.beginPath(); c.arc(8, 9, 5.5, -Math.PI / 2 + 0.65, -Math.PI / 2 - 0.65 + 2 * Math.PI); c.stroke()
            c.beginPath(); c.moveTo(8, 2); c.lineTo(8, 8); c.stroke()
        } else if (kind === "lock") {
            c.beginPath(); c.arc(8, 6.2, 3.2, Math.PI, 0, false); c.stroke()
            c.beginPath(); c.rect(3.5, 6.5, 9, 6.8); c.fill()
        } else if (kind === "reboot") {
            c.beginPath(); c.arc(8, 8, 5.5, -0.4, 4.5); c.stroke()
            c.beginPath(); c.moveTo(4.7, 4.9); c.lineTo(6.8, 2.6); c.lineTo(3.9, 1.4); c.stroke()
        } else {
            c.beginPath(); c.arc(8, 8, 6, 0, 2 * Math.PI); c.fill()
            c.globalCompositeOperation = "destination-out"
            c.beginPath(); c.arc(11.5, 5.5, 5, 0, 2 * Math.PI); c.fill()
        }
    }

    // Botón ancho de la franja: Bloquear / Suspender / Reiniciar / Apagar
    component FilaEnergia: Rectangle {
        id: fe
        property string kind: "lock"
        property string texto: ""
        property bool principal: false        // Apagar: blanco con texto rojo
        signal clicked()
        width: parent ? parent.width : 0
        height: principal ? 44 : 38
        radius: 10
        color: principal ? (feRaton.containsMouse ? "#ffffff" : Qt.rgba(1, 1, 1, 0.93))
                         : (feRaton.containsMouse ? Qt.rgba(1, 1, 1, 0.30) : Qt.rgba(1, 1, 1, 0.17))
        Behavior on color { ColorAnimation { duration: 110 } }
        readonly property color tinta: principal ? "#c6352c" : "#ffffff"
        Canvas {
            id: feIcono
            x: 18
            anchors.verticalCenter: parent.verticalCenter
            width: 16; height: 16
            onPaint: launcher.dibujarEnergia(getContext("2d"), fe.kind, fe.tinta)
        }
        Text {
            anchors.left: feIcono.right
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: fe.texto
            color: fe.tinta
            font.pixelSize: 13
            font.weight: fe.principal ? Font.DemiBold : Font.Medium
        }
        MouseArea {
            id: feRaton
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: fe.clicked()
        }
    }

    // ---------- FONDO DE VIDRIO ----------
    GlassPanel {
        anchors.fill: parent
        radius: launcher.panelRadius
        dark: titanTheme.isDark
        tint: launcher.hasGlass
              ? (titanTheme.isDark ? Qt.rgba(0.09, 0.10, 0.14, 0.50) : Qt.rgba(0.97, 0.97, 0.99, 0.50))
              : (titanTheme.isDark ? Qt.rgba(0.12, 0.12, 0.14, 0.88) : Qt.rgba(0.96, 0.96, 0.97, 0.88))
        wallpaper: launcher.wallpaperPath
        originX: launcher.glassOriginX
        originY: launcher.glassOriginY
        sceneWidth: (typeof Screen !== "undefined" && Screen.width > 0) ? Screen.width : 1920
        sceneHeight: (typeof Screen !== "undefined" && Screen.height > 0) ? Screen.height : 1080
        borderColor: titanTheme.isDark ? Qt.rgba(1, 1, 1, 0.20) : Qt.rgba(1, 1, 1, 0.45)
        highlightColor: titanTheme.specularGlow
    }

    // ---------- 1. BUSCADOR ----------
    Rectangle {
        id: searchContainer
        anchors.top: parent.top
        anchors.topMargin: 20
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: launcher.margenDer
        anchors.rightMargin: 22
        height: 42
        radius: 12
        color: titanTheme.contentCardBg
        border.color: searchField.activeFocus ? titanTheme.accent : titanTheme.contentCardBorder
        border.width: searchField.activeFocus ? 1.5 : 1
        Behavior on border.color { ColorAnimation { duration: 160 } }

        Row {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 14
            spacing: 10

            Item {
                width: 20
                height: 20
                anchors.verticalCenter: parent.verticalCenter

                Canvas {
                    id: searchIconCanvas
                    anchors.fill: parent
                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.reset()
                        ctx.strokeStyle = searchField.activeFocus ? titanTheme.accent : titanTheme.contentTextSecondary
                        ctx.lineWidth = 2.0
                        ctx.lineCap = "round"
                        ctx.beginPath()
                        ctx.arc(8, 8, 5.5, 0, Math.PI * 2)
                        ctx.stroke()
                        ctx.beginPath()
                        ctx.moveTo(12.5, 12.5)
                        ctx.lineTo(17, 17)
                        ctx.stroke()
                    }
                    Connections {
                        target: searchField
                        function onActiveFocusChanged() { searchIconCanvas.requestPaint() }
                    }
                    Connections {
                        target: titanTheme
                        function onIsDarkChanged() { searchIconCanvas.requestPaint() }
                    }
                }
            }

            TextField {
                id: searchField
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - 64
                placeholderText: qsTr("Escribe para buscar aplicaciones, ajustes y archivos")
                font.pixelSize: 13
                focus: true
                background: null
                color: titanTheme.contentTextPrimary
                placeholderTextColor: titanTheme.contentTextSecondary

                onTextChanged: {
                    launcherBackend.search(text)
                    launcher.selectedIndex = appGrid.count > 0 ? 0 : -1
                }

                Keys.onEscapePressed: {
                    if (launcher.menuApp !== null || launcher.propsVisible || launcher.confirmarQuitar) launcher.cerrarMenus()
                    else if (text.length > 0) text = ""
                    else if (launcher.vistaTodas) { launcher.vistaTodas = false; launcher.launcherBackendCategoriaInicio() }
                    else shellBackend.closeLauncher()
                }

                Keys.onPressed: (event) => {
                    if ((event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab) && text.length === 0) {
                        launcher.cambiarCategoria(event.key === Qt.Key_Backtab ? -1 : 1); event.accepted = true
                    } else if (event.key === Qt.Key_Down) {
                        launcher.moveSelection(launcher.columns); event.accepted = true
                    } else if (event.key === Qt.Key_Up) {
                        launcher.moveSelection(-launcher.columns); event.accepted = true
                    } else if (event.key === Qt.Key_Right && cursorPosition === text.length) {
                        launcher.moveSelection(1); event.accepted = true
                    } else if (event.key === Qt.Key_Left && cursorPosition === 0) {
                        launcher.moveSelection(-1); event.accepted = true
                    }
                }

                Keys.onReturnPressed: launcher.abrirPrimero()
                Keys.onEnterPressed: launcher.abrirPrimero()
            }

            // Botón limpiar (cruz dibujada)
            Item {
                width: 20
                height: 20
                anchors.verticalCenter: parent.verticalCenter
                visible: searchField.text.length > 0

                Rectangle {
                    anchors.fill: parent
                    radius: 10
                    color: clearMouse.containsMouse ? Qt.rgba(0, 0, 0, 0.18) : Qt.rgba(0, 0, 0, 0.10)
                    Behavior on color { ColorAnimation { duration: 100 } }
                }
                Rectangle { anchors.centerIn: parent; width: 9; height: 1.5; radius: 1; rotation: 45;  color: titanTheme.contentTextPrimary }
                Rectangle { anchors.centerIn: parent; width: 9; height: 1.5; radius: 1; rotation: -45; color: titanTheme.contentTextPrimary }

                MouseArea {
                    id: clearMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: { searchField.text = ""; searchField.forceActiveFocus() }
                }
            }
        }
    }

    // ---------- 2. INICIO: tus apps, carpetas y «Seguir donde lo dejaste» ----------
    component Titulo: Text {
        color: titanTheme.contentTextPrimary
        font.pixelSize: 13
        font.weight: Font.DemiBold
    }

    Item {
        id: vistaInicio
        visible: launcher.enInicio
        anchors.top: searchContainer.bottom
        anchors.topMargin: 16
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 18
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: launcher.margenDer
        anchors.rightMargin: 22

        Titulo { id: tTusApps; x: 4; text: qsTr("Tus apps") }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 4
            anchors.verticalCenter: tTusApps.verticalCenter
            text: qsTr("Todas ›")
            color: ratonTodas.containsMouse ? titanTheme.accent : titanTheme.contentTextSecondary
            font.pixelSize: 12
            MouseArea {
                id: ratonTodas
                anchors.fill: parent
                anchors.margins: -6
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: launcher.elegirCategoria("todas")
            }
        }

        Grid {
            id: rejillaInicio
            anchors.top: tTusApps.bottom
            anchors.topMargin: 6
            columns: launcher.columns
            Repeater {
                model: launcher.inicioApps
                delegate: AppCell {
                    required property var modelData
                    required property int index
                    width: Math.floor(vistaInicio.width / launcher.columns)
                    height: 88
                    appName: modelData.name
                    iconSource: launcher.iconFor(modelData.icon)
                    selected: launcher.selectedIndex === index
                    textColor: titanTheme.contentTextPrimary
                    hoverColor: titanTheme.itemHover
                    ringColor: titanTheme.glassBorder
                    onEntered: launcher.selectedIndex = index
                    onClicked: launcher.launchApp(modelData)
                    onMenuPedido: (x, y) => launcher.abrirMenu(modelData, this, x, y)
                }
            }
        }

        Titulo { id: tCarpetas; x: 4; anchors.top: rejillaInicio.bottom; anchors.topMargin: 12; text: qsTr("Carpetas"); visible: launcher.carpetas.length > 0 }
        Row {
            id: filaCarpetas
            anchors.top: tCarpetas.bottom
            anchors.topMargin: 8
            spacing: 8
            visible: launcher.carpetas.length > 0
            Repeater {
                model: launcher.carpetas
                delegate: Rectangle {
                    required property var modelData
                    height: 34
                    width: filaCarpeta.implicitWidth + 26
                    radius: 17
                    color: ratonCarpeta.containsMouse ? titanTheme.itemHover : titanTheme.contentCardBg
                    border.color: titanTheme.contentCardBorder
                    Row {
                        id: filaCarpeta
                        anchors.centerIn: parent
                        spacing: 8
                        Image {
                            width: 20; height: 20
                            anchors.verticalCenter: parent.verticalCenter
                            source: desktopBackend.iconoDe(modelData.ruta)
                            sourceSize: Qt.size(40, 40)
                            asynchronous: true
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.nombre
                            color: titanTheme.contentTextPrimary
                            font.pixelSize: 12
                            font.weight: Font.Medium
                        }
                    }
                    MouseArea {
                        id: ratonCarpeta
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: launcher.abrirArchivo(modelData)
                    }
                }
            }
        }

        Titulo { id: tSeguir; x: 4; anchors.top: filaCarpetas.visible ? filaCarpetas.bottom : rejillaInicio.bottom; anchors.topMargin: 18; text: qsTr("Seguir donde lo dejaste") }
        Text {
            anchors.top: tSeguir.bottom
            anchors.topMargin: 10
            x: 4
            visible: launcher.recientes.length === 0
            text: qsTr("Los archivos que abras aparecerán aquí.")
            color: titanTheme.contentTextSecondary
            font.pixelSize: 12
        }
        Row {
            anchors.top: tSeguir.bottom
            anchors.topMargin: 8
            anchors.bottom: parent.bottom
            spacing: 10
            Repeater {
                model: launcher.recientes
                delegate: Rectangle {
                    id: tarjeta
                    required property var modelData
                    width: Math.floor((vistaInicio.width - 20) / 3)
                    height: parent.height
                    radius: 12
                    color: ratonTarjeta.containsMouse ? titanTheme.itemHover : titanTheme.contentCardBg
                    border.color: titanTheme.contentCardBorder
                    // Vista previa: la imagen misma o una «hoja» con su icono
                    Rectangle {
                        id: hoja
                        anchors.top: parent.top
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.margins: 7
                        height: parent.height - 56
                        radius: 7
                        clip: true
                        color: titanTheme.isDark ? "#e9eaee" : "#ffffff"
                        border.color: Qt.rgba(0, 0, 0, 0.08)
                        Image {
                            anchors.fill: parent
                            visible: tarjeta.modelData.imagen
                            source: tarjeta.modelData.imagen ? "file://" + tarjeta.modelData.ruta : ""
                            sourceSize: Qt.size(320, 200)
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                        }
                        Column {
                            visible: !tarjeta.modelData.imagen
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 7
                            Repeater {
                                model: [0.55, 0.9, 0.9, 0.7, 0.85]
                                delegate: Rectangle { required property real modelData; width: hoja.width * modelData - 24; height: 4; radius: 2; color: "#c9ccd4" }
                            }
                        }
                    }
                    Row {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.margins: 10
                        spacing: 8
                        Image {
                            width: 22; height: 22
                            anchors.verticalCenter: parent.verticalCenter
                            source: desktopBackend.iconoDe(tarjeta.modelData.ruta)
                            sourceSize: Qt.size(44, 44)
                            asynchronous: true
                        }
                        Column {
                            width: parent.width - 30
                            anchors.verticalCenter: parent.verticalCenter
                            Text { width: parent.width; text: tarjeta.modelData.nombre; elide: Text.ElideMiddle; color: titanTheme.contentTextPrimary; font.pixelSize: 12; font.weight: Font.DemiBold }
                            Text { text: tarjeta.modelData.cuando; color: titanTheme.contentTextSecondary; font.pixelSize: 10 }
                        }
                    }
                    MouseArea {
                        id: ratonTarjeta
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: launcher.abrirArchivo(tarjeta.modelData)
                    }
                }
            }
        }
    }

    // ---------- 3. ENCABEZADO DE SECCIÓN ----------
    Item {
        id: headerRow
        visible: !launcher.enInicio
        anchors.top: searchContainer.bottom
        anchors.topMargin: 14
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: launcher.margenDer + 2
        anchors.rightMargin: 24
        height: 28

        Text {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            visible: searchField.text.length > 0
            text: appGrid.count > 0 ? qsTr("Aplicaciones") : ""
            color: titanTheme.contentTextSecondary
            font.pixelSize: 11
            font.weight: Font.DemiBold
        }

        // Volver al inicio
        Rectangle {
            id: atras
            visible: searchField.text.length === 0
            width: visible ? 26 : 0
            height: 26
            radius: 13
            anchors.verticalCenter: parent.verticalCenter
            color: ratonAtras.containsMouse ? titanTheme.itemHover : "transparent"
            border.color: titanTheme.contentCardBorder
            Text { anchors.centerIn: parent; text: "‹"; color: titanTheme.contentTextPrimary; font.pixelSize: 17 }
            MouseArea {
                id: ratonAtras
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: { launcher.vistaTodas = false; launcher.launcherBackendCategoriaInicio(); searchField.forceActiveFocus() }
            }
        }

        // Categorías (Todas, Productividad, Internet...). "Todas" deja fuera
        // las herramientas del sistema; están en "Sistema" y al buscar.
        ListView {
            id: filaCategorias
            anchors.fill: parent
            anchors.leftMargin: atras.width + 8
            visible: searchField.text.length === 0
            orientation: ListView.Horizontal
            spacing: 6
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: launcherBackend.categorias
            currentIndex: {
                for (var i = 0; i < count; ++i)
                    if (launcherBackend.categorias[i].id === launcherBackend.categoria) return i
                return 0
            }
            onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)
            delegate: Rectangle {
                required property var modelData
                required property int index
                readonly property bool elegida: launcherBackend.categoria === modelData.id
                height: 26
                width: textoCategoria.implicitWidth + 24
                radius: 13
                color: elegida ? titanTheme.accent
                       : (ratonCategoria.containsMouse ? titanTheme.itemHover : "transparent")
                border.width: elegida ? 0 : 1
                border.color: titanTheme.contentCardBorder
                Behavior on color { ColorAnimation { duration: 120 } }
                Text {
                    id: textoCategoria
                    anchors.centerIn: parent
                    text: modelData.nombre
                    color: elegida ? "#ffffff" : titanTheme.contentTextPrimary
                    font.pixelSize: 12
                    font.weight: elegida ? Font.DemiBold : Font.Medium
                }
                MouseArea {
                    id: ratonCategoria
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: launcher.elegirCategoria(modelData.id)
                }
            }
        }
    }

    // ---------- 4. REJILLA ----------
    GridView {
        id: appGrid
        visible: !launcher.enInicio
        anchors.top: headerRow.bottom
        anchors.topMargin: 6
        anchors.bottom: otrosResultados.visible ? otrosResultados.top : parent.bottom
        anchors.bottomMargin: 14
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: launcher.margenDer
        anchors.rightMargin: 22
        clip: true

        cellWidth: Math.floor(width / launcher.columns)
        cellHeight: 92
        model: launcherBackend.apps
        cacheBuffer: 500
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.VerticalFlick

        onCountChanged: {
            if (count === 0) launcher.selectedIndex = -1
            else if (launcher.selectedIndex < 0) launcher.selectedIndex = 0
            else if (launcher.selectedIndex > count - 1) launcher.selectedIndex = count - 1
        }

        ScrollBar.vertical: ScrollBar {
            id: vScrollBar
            active: appGrid.moving || appGrid.flicking || hovered
            width: 6
            policy: ScrollBar.AsNeeded
            contentItem: Rectangle {
                implicitWidth: 6
                radius: 3
                color: vScrollBar.pressed ? titanTheme.accent
                       : (vScrollBar.hovered ? Qt.rgba(1, 1, 1, 0.50) : Qt.rgba(1, 1, 1, 0.28))
                Behavior on color { ColorAnimation { duration: 140 } }
            }
        }

        delegate: AppCell {
            width: appGrid.cellWidth
            height: appGrid.cellHeight
            appName: modelData ? modelData.name : ""
            iconSource: launcher.iconFor(modelData ? modelData.icon : "")
            selected: launcher.selectedIndex === index
            textColor: titanTheme.contentTextPrimary
            hoverColor: titanTheme.itemHover
            ringColor: titanTheme.glassBorder
            onEntered: launcher.selectedIndex = index
            onClicked: launcher.launchApp(modelData)
            onMenuPedido: (x, y) => launcher.abrirMenu(modelData, this, x, y)
        }
    }

    // Estado vacío
    Column {
        anchors.centerIn: appGrid
        spacing: 6
        visible: appGrid.count === 0 && searchField.text.length > 0 && !otrosResultados.visible

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("Sin resultados para «%1»").arg(searchField.text)
            color: titanTheme.contentTextPrimary
            font.pixelSize: 14
            font.weight: Font.Medium
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("Revisa la ortografía o prueba con otro nombre.")
            color: titanTheme.contentTextSecondary
            font.pixelSize: 12
        }
    }

    // ---------- 4b. AL BUSCAR: AJUSTES Y ARCHIVOS ----------
    // Todo se busca en este equipo y solo al escribir (sin indexador).
    component FilaResultado: Rectangle {
        id: filaRes
        property string icono: ""
        property string simbolo: ""
        property string titulo: ""
        property string detalle: ""
        signal elegida()
        width: parent ? parent.width : 0
        height: 38
        radius: 8
        color: zonaRes.containsMouse ? titanTheme.itemHover : "transparent"
        Rectangle {
            id: cajaIcono
            x: 6; anchors.verticalCenter: parent.verticalCenter
            width: 26; height: 26; radius: 7
            color: filaRes.icono === "" ? Qt.rgba(titanTheme.accent.r, titanTheme.accent.g, titanTheme.accent.b, 0.16) : "transparent"
            Image {
                anchors.fill: parent
                visible: filaRes.icono !== ""
                source: filaRes.icono
                sourceSize: Qt.size(52, 52)
                fillMode: Image.PreserveAspectFit
                asynchronous: true
            }
            Text {
                anchors.centerIn: parent
                visible: filaRes.icono === ""
                text: filaRes.simbolo
                color: titanTheme.accent
                font.pixelSize: 14
            }
        }
        Column {
            anchors.left: cajaIcono.right; anchors.leftMargin: 10
            anchors.right: parent.right; anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            Text {
                width: parent.width
                text: filaRes.titulo
                color: titanTheme.contentTextPrimary
                font.pixelSize: 12; font.weight: Font.Medium
                elide: Text.ElideMiddle
            }
            Text {
                width: parent.width
                text: filaRes.detalle
                color: titanTheme.contentTextSecondary
                font.pixelSize: 10
                elide: Text.ElideMiddle
            }
        }
        MouseArea {
            id: zonaRes
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: filaRes.elegida()
        }
    }

    Item {
        id: otrosResultados
        readonly property int maxFilas: appGrid.count === 0 ? 8 : 4
        readonly property int nAjustes: Math.min(launcherBackend.ajustes.length, maxFilas)
        readonly property int nArchivos: Math.min(launcherBackend.archivos.length, maxFilas)
        readonly property bool hayArchivos: nArchivos > 0 || launcherBackend.buscandoArchivos
        visible: searchField.text.trim().length >= 2 && (nAjustes > 0 || hayArchivos)
        // Sin apps que mostrar, los resultados suben arriba del todo
        anchors.top: appGrid.count === 0 ? headerRow.top : undefined
        anchors.bottom: appGrid.count === 0 ? undefined : parent.bottom
        anchors.bottomMargin: 14
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: launcher.margenDer
        anchors.rightMargin: 22
        height: 24 + 38 * Math.max(nAjustes, nArchivos, 1)

        Rectangle {
            anchors.top: parent.top; anchors.topMargin: -4
            width: parent.width; height: 1
            color: titanTheme.glassBorder; opacity: 0.6
            visible: appGrid.count > 0
        }

        Row {
            anchors.fill: parent
            spacing: 16
            Column {
                id: colAjustes
                visible: otrosResultados.nAjustes > 0
                width: otrosResultados.hayArchivos ? (parent.width - 16) * 0.42 : parent.width
                Text {
                    height: 24
                    verticalAlignment: Text.AlignVCenter
                    text: qsTr("Ajustes")
                    color: titanTheme.contentTextSecondary
                    font.pixelSize: 11; font.weight: Font.DemiBold
                }
                Repeater {
                    model: launcherBackend.ajustes.slice(0, otrosResultados.nAjustes)
                    delegate: FilaResultado {
                        required property var modelData
                        simbolo: "⚙"
                        titulo: modelData.titulo
                        detalle: modelData.detalle
                        onElegida: launcher.abrirAjuste(modelData)
                    }
                }
            }
            Column {
                visible: otrosResultados.hayArchivos
                width: colAjustes.visible ? parent.width - colAjustes.width - 16 : parent.width
                Text {
                    height: 24
                    verticalAlignment: Text.AlignVCenter
                    text: launcherBackend.buscandoArchivos && otrosResultados.nArchivos === 0
                          ? qsTr("Buscando archivos…") : qsTr("Archivos")
                    color: titanTheme.contentTextSecondary
                    font.pixelSize: 11; font.weight: Font.DemiBold
                }
                Repeater {
                    model: launcherBackend.archivos.slice(0, otrosResultados.nArchivos)
                    delegate: FilaResultado {
                        required property var modelData
                        icono: desktopBackend.iconoDe(modelData.ruta)
                        titulo: modelData.nombre
                        detalle: modelData.carpeta
                        onElegida: launcher.abrirArchivo(modelData)
                    }
                }
            }
        }
    }

    // ---------- 5. FRANJA «AMANECER»: sol, saludo, fecha y energía ----------
    Timer {
        id: reloj
        property var ahora: new Date()
        interval: 15000
        repeat: true
        running: launcher.open
        onTriggered: ahora = new Date()
    }

    Item {
        id: franja
        width: launcher.anchoFranja
        height: parent.height
        clip: true      // recorta las esquinas derechas y los rayos del sol

        Rectangle {
            width: parent.width + launcher.panelRadius + 2
            height: parent.height
            radius: launcher.panelRadius
            gradient: Gradient {
                GradientStop { position: 0.0;  color: "#eba63f" }
                GradientStop { position: 0.45; color: "#e68a2e" }
                GradientStop { position: 0.75; color: "#c45f45" }
                GradientStop { position: 1.0;  color: "#7d3566" }
            }
        }

        // El sol de Inti asomando por la esquina, con sus rayos
        Item {
            id: solFranja
            x: parent.width - 52 - width / 2
            y: 112 - height / 2
            width: 330; height: 330
            Canvas {
                anchors.fill: parent
                onPaint: {
                    var c = getContext("2d"), m = width / 2
                    c.reset()
                    c.strokeStyle = Qt.rgba(1, 0.97, 0.88, 0.42)
                    c.lineWidth = 1.6
                    c.lineCap = "round"
                    for (var i = 0; i < 28; ++i) {
                        var a = 2 * Math.PI * i / 28, r1 = 70, r2 = (i % 2) ? 120 : 160
                        c.beginPath()
                        c.moveTo(m + r1 * Math.cos(a), m + r1 * Math.sin(a))
                        c.lineTo(m + r2 * Math.cos(a), m + r2 * Math.sin(a))
                        c.stroke()
                    }
                }
            }
            Rectangle {
                anchors.centerIn: parent
                width: 112; height: 112; radius: 56
                color: Qt.rgba(1, 0.93, 0.74, 0.30)
            }
            Image {
                anchors.centerIn: parent
                width: 92; height: 92
                source: "qrc:/icons/solaris-logo.png"
                sourceSize: Qt.size(184, 184)
                fillMode: Image.PreserveAspectFit
                smooth: true
                mipmap: true
            }
        }

        Column {
            id: saludo
            x: 28
            y: 196
            width: parent.width - 48
            spacing: 2
            Text {
                text: {
                    var h = reloj.ahora.getHours()
                    return (h >= 5 && h < 12 ? qsTr("Buenos días") : h >= 12 && h < 20 ? qsTr("Buenas tardes") : qsTr("Buenas noches"))
                           + (launcher.nombre !== "" ? "," : "")
                }
                color: "#fffaf0"
                font.pixelSize: 21
            }
            Text {
                width: parent.width
                visible: launcher.nombre !== ""
                text: launcher.nombre
                color: "#ffffff"
                font.pixelSize: 29
                font.weight: Font.Bold
                elide: Text.ElideRight
            }
            Item { width: 1; height: 14 }
            Text {
                text: { var t = Qt.locale("es_ES").toString(reloj.ahora, "dddd, d 'de' MMMM"); return t.charAt(0).toUpperCase() + t.slice(1) }
                color: Qt.rgba(1, 0.98, 0.94, 0.92)
                font.pixelSize: 13
            }
            Text {
                text: Qt.formatTime(reloj.ahora, "HH:mm")
                color: Qt.rgba(1, 0.98, 0.94, 0.92)
                font.pixelSize: 13
            }
        }

        Column {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 22
            spacing: 9
            FilaEnergia { kind: "lock"; texto: qsTr("Bloquear"); onClicked: { shellBackend.closeLauncher(); shellBackend.lockScreen() } }
            FilaEnergia { kind: "sleep"; texto: qsTr("Suspender"); onClicked: { shellBackend.closeLauncher(); shellBackend.suspend() } }
            FilaEnergia { kind: "reboot"; texto: qsTr("Reiniciar"); onClicked: launcher.pendingPower = "reboot" }
            Item { width: 1; height: 14 }
            FilaEnergia { kind: "power"; texto: qsTr("Apagar"); principal: true; onClicked: launcher.pendingPower = "poweroff" }
        }
    }

    // ---------- 6. CONFIRMACIÓN DE REINICIO / APAGADO ----------
    Rectangle {
        id: confirmOverlay
        anchors.fill: parent
        radius: launcher.panelRadius
        color: Qt.rgba(0, 0, 0, 0.42)
        z: 200
        opacity: launcher.pendingPower !== "" ? 1.0 : 0.0
        visible: opacity > 0.01
        Behavior on opacity { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }

        MouseArea { anchors.fill: parent; onClicked: launcher.cancelPower() }

        Rectangle {
            id: confirmCard
            width: 300
            height: confirmCol.height + 36
            anchors.centerIn: parent
            radius: 16
            color: titanTheme.isDark ? Qt.rgba(0.16, 0.17, 0.22, 0.97) : Qt.rgba(0.98, 0.98, 1.0, 0.97)
            border.color: titanTheme.glassBorder
            border.width: 1
            focus: confirmOverlay.visible
            scale: launcher.pendingPower !== "" ? 1.0 : 0.94
            Behavior on scale { NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }

            Keys.onEscapePressed: launcher.cancelPower()
            Keys.onReturnPressed: launcher.runPower(launcher.pendingPower)
            Keys.onEnterPressed: launcher.runPower(launcher.pendingPower)

            MouseArea { anchors.fill: parent }

            Column {
                id: confirmCol
                anchors.top: parent.top
                anchors.topMargin: 18
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 18
                anchors.rightMargin: 18
                spacing: 6

                Text {
                    width: parent.width
                    text: launcher.pendingPower === "poweroff" ? qsTr("¿Apagar el equipo?") : qsTr("¿Reiniciar el equipo?")
                    color: titanTheme.contentTextPrimary
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                }

                Text {
                    width: parent.width
                    text: qsTr("Se cerrarán todas las aplicaciones abiertas.")
                    color: titanTheme.contentTextSecondary
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                }

                Item { width: 1; height: 8 }

                Row {
                    width: parent.width
                    spacing: 8

                    Rectangle {
                        width: (parent.width - 8) / 2
                        height: 32
                        radius: 9
                        color: cancelMouse.containsMouse ? Qt.rgba(1, 1, 1, 0.20) : Qt.rgba(1, 1, 1, 0.10)
                        Text {
                            anchors.centerIn: parent
                            text: qsTr("Cancelar")
                            color: titanTheme.contentTextPrimary
                            font.pixelSize: 12
                            font.weight: Font.Medium
                        }
                        MouseArea {
                            id: cancelMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: launcher.cancelPower()
                        }
                    }

                    Rectangle {
                        width: (parent.width - 8) / 2
                        height: 32
                        radius: 9
                        color: okMouse.containsMouse ? "#ff6259" : "#ff453a"
                        Text {
                            anchors.centerIn: parent
                            text: launcher.pendingPower === "poweroff" ? qsTr("Apagar") : qsTr("Reiniciar")
                            color: "#ffffff"
                            font.pixelSize: 12
                            font.weight: Font.Medium
                        }
                        MouseArea {
                            id: okMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: launcher.runPower(launcher.pendingPower)
                        }
                    }
                }
            }
        }
    }
    // ================= Menú del clic derecho, Propiedades y Desinstalar =================
    Item {
        id: capaMenu
        anchors.fill: parent
        z: 300
        visible: launcher.menuApp !== null || launcher.propsVisible || launcher.confirmarQuitar

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onPressed: launcher.cerrarMenus()
            onWheel: (w) => { w.accepted = true }
        }

        // Menú opaco junto al puntero
        Rectangle {
            id: menuCaja
            visible: launcher.menuApp !== null
            width: 230
            height: menuCol.implicitHeight + 12
            x: launcher.posMenu(launcher.menuX, width, launcher.width)
            y: launcher.posMenu(launcher.menuY, height, launcher.height)
            radius: 9
            color: titanTheme.isDark ? "#161618" : "#ffffff"
            border.color: titanTheme.isDark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(0, 0, 0, 0.14)
            MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons }
            Column {
                id: menuCol
                x: 6; y: 6
                width: parent.width - 12
                Repeater {
                    model: launcher.menuApp !== null ? launcher.opcionesMenu() : []
                    delegate: Item {
                        id: fila
                        required property var modelData
                        width: menuCol.width
                        height: modelData.sep ? 9 : (modelData.off && modelData.nota ? 40 : 28)
                        Rectangle {
                            visible: !!fila.modelData.sep
                            anchors.centerIn: parent
                            width: parent.width - 16; height: 1
                            color: titanTheme.isDark ? Qt.rgba(1, 1, 1, 0.10) : Qt.rgba(0, 0, 0, 0.10)
                        }
                        Rectangle {
                            visible: !fila.modelData.sep
                            anchors.fill: parent
                            radius: 5
                            readonly property bool activa: zonaFila.containsMouse && !fila.modelData.off
                            color: activa ? (fila.modelData.peligro ? "#e5372c" : titanTheme.accent) : "transparent"
                            Column {
                                anchors.left: parent.left
                                anchors.leftMargin: 12
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                Text {
                                    width: parent.width
                                    text: fila.modelData.t || ""
                                    elide: Text.ElideRight
                                    font.pixelSize: 12
                                    color: parent.parent.activa ? "#ffffff"
                                         : fila.modelData.off ? titanTheme.contentTextSecondary
                                         : (fila.modelData.peligro ? "#e5372c" : titanTheme.contentTextPrimary)
                                }
                                Text {
                                    visible: !!fila.modelData.off && !!fila.modelData.nota
                                    text: fila.modelData.nota || ""
                                    font.pixelSize: 10
                                    color: titanTheme.contentTextSecondary
                                }
                            }
                            MouseArea {
                                id: zonaFila
                                anchors.fill: parent
                                hoverEnabled: true
                                enabled: !fila.modelData.sep && !fila.modelData.off
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    var accion = fila.modelData.a
                                    launcher.menuApp = null
                                    accion()
                                }
                            }
                        }
                    }
                }
            }
        }

        // Propiedades
        Rectangle {
            visible: launcher.propsVisible
            anchors.centerIn: parent
            width: Math.min(parent.width - 60, 460)
            height: propsCol.implicitHeight + 36
            radius: 14
            color: titanTheme.isDark ? "#161618" : "#ffffff"
            border.color: titanTheme.isDark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(0, 0, 0, 0.14)
            MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons }
            Column {
                id: propsCol
                x: 20; y: 18
                width: parent.width - 40
                spacing: 8
                Text { text: "Propiedades"; font.pixelSize: 15; font.bold: true; color: titanTheme.contentTextPrimary }
                Repeater {
                    model: launcher.propsLista
                    delegate: Row {
                        required property var modelData
                        width: propsCol.width
                        spacing: 10
                        Text { width: 92; text: modelData.k; font.pixelSize: 12; color: titanTheme.contentTextSecondary; horizontalAlignment: Text.AlignRight }
                        Text { width: parent.width - 102; text: modelData.v; font.pixelSize: 12; color: titanTheme.contentTextPrimary; wrapMode: Text.WrapAnywhere }
                    }
                }
                Item { width: 1; height: 4 }
                Rectangle {
                    anchors.right: parent.right
                    width: 90; height: 30; radius: 8
                    color: titanTheme.accent
                    Text { anchors.centerIn: parent; text: "Cerrar"; color: "#ffffff"; font.pixelSize: 12; font.bold: true }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: launcher.propsVisible = false }
                }
            }
        }

        // Confirmar desinstalación (luego polkit pide la contraseña)
        Rectangle {
            visible: launcher.confirmarQuitar
            anchors.centerIn: parent
            width: 340
            height: quitarCol.implicitHeight + 40
            radius: 14
            color: titanTheme.isDark ? "#161618" : "#ffffff"
            border.color: titanTheme.isDark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(0, 0, 0, 0.14)
            MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons }
            Column {
                id: quitarCol
                x: 20; y: 20
                width: parent.width - 40
                spacing: 12
                Text {
                    width: parent.width
                    text: "¿Desinstalar " + (launcher.appQuitar ? launcher.appQuitar.name : "") + "?"
                    font.pixelSize: 15; font.bold: true; wrapMode: Text.Wrap
                    color: titanTheme.contentTextPrimary
                }
                Text {
                    width: parent.width
                    text: "Se quitará del equipo para todas las cuentas. Por tu seguridad, se pedirá la contraseña de administrador."
                    font.pixelSize: 12; wrapMode: Text.Wrap
                    color: titanTheme.contentTextSecondary
                }
                Row {
                    anchors.right: parent.right
                    spacing: 8
                    Rectangle {
                        width: 90; height: 30; radius: 8
                        color: titanTheme.isDark ? "#2a2a2e" : "#ececf0"
                        Text { anchors.centerIn: parent; text: "Cancelar"; color: titanTheme.contentTextPrimary; font.pixelSize: 12 }
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: launcher.confirmarQuitar = false }
                    }
                    Rectangle {
                        width: 100; height: 30; radius: 8
                        color: "#e5372c"
                        Text { anchors.centerIn: parent; text: "Desinstalar"; color: "#ffffff"; font.pixelSize: 12; font.bold: true }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                var app = launcher.appQuitar
                                launcher.confirmarQuitar = false
                                // Se cierra el menú de inicio: la ventana de la
                                // contraseña no debe quedar tapada
                                shellBackend.closeLauncher()
                                launcherBackend.desinstalar(app.desktop, app.name)
                            }
                        }
                    }
                }
            }
        }
    }

    // Aviso breve (acceso directo creado, desinstalado...)
    Rectangle {
        z: 310
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 18
        visible: launcher.aviso !== "" && avisoTimer.running
        width: avisoTexto.implicitWidth + 28
        height: 30
        radius: 15
        color: titanTheme.isDark ? "#161618" : "#ffffff"
        border.color: titanTheme.isDark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(0, 0, 0, 0.14)
        Text { id: avisoTexto; anchors.centerIn: parent; text: launcher.aviso; font.pixelSize: 12; color: titanTheme.contentTextPrimary }
    }
    Timer { id: avisoTimer; interval: 3000 }
}
