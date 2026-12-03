import QtQuick
import QtQuick.Window

// Escritorio «islas» (cristal líquido): sin barra de arriba, abajo hay
//   - a la izquierda, una gota «Buscar» y otra con los avisos;
//   - a la derecha, la bandeja: ⌃ con los iconos de apps en segundo plano
//     (Steam...), Wi-Fi + Bluetooth + batería juntos (abren el panel de
//     control), el reloj (abre el calendario) y mostrar el escritorio.
// El Dock (con Inicio y Escritorios a su izquierda) va en su propia ventana.
// La ventana reserva la franja de abajo: las ventanas maximizadas no tapan las islas.
Item {
    id: islas
    anchors.fill: parent

    TitanTheme { id: tema }
    readonly property bool oscuro: tema.isDark
    readonly property color tinta: oscuro ? "white" : "#1d1d1f"
    readonly property color tintaSuave: oscuro ? Qt.rgba(1, 1, 1, 0.62) : Qt.rgba(0, 0, 0, 0.55)
    readonly property color resalte: oscuro ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(0, 0, 0, 0.07)

    // Mismo alto que el Dock (Ajustes > Escritorio y Dock > tamaño)
    readonly property int alto: { prefs.version; return Math.max(28, Math.min(64, prefs.i("Dock/tamano"))) + 22 }
    readonly property int margen: 8
    readonly property real yIsla: height - alto - margen
    readonly property real origenY: (Screen.height > 0 ? Screen.height : height) - height

    property bool bandejaAbierta: false
    readonly property var elementosBandeja: (typeof bandeja !== "undefined") ? bandeja.elementos : []
    onElementosBandejaChanged: if (elementosBandeja.length === 0) bandejaAbierta = false

    property date ahora: new Date()
    Timer { interval: 1000; running: true; repeat: true; onTriggered: islas.ahora = new Date() }

    // ---------- Zonas que reciben el ratón (el resto deja pasar los clics) ----------
    function actualizarMascara() {
        if (!islas.Window.window) return
        var r = [Qt.rect(izquierda.x - 4, yIsla - 4, izquierda.width + 8, alto + 8),
                 Qt.rect(derecha.x - 4, yIsla - 4, derecha.width + 8, alto + 8)]
        if (bandejaAbierta)
            r.push(Qt.rect(popBandeja.x - 4, popBandeja.y - 4, popBandeja.width + 8, popBandeja.height + 8))
        shellBackend.ponerMascara(islas.Window.window, r)
    }
    Timer { id: retrasoMascara; interval: 30; onTriggered: islas.actualizarMascara() }
    onWidthChanged: retrasoMascara.restart()
    onHeightChanged: retrasoMascara.restart()
    onBandejaAbiertaChanged: retrasoMascara.restart()
    Component.onCompleted: retrasoMascara.restart()

    // ======================= Izquierda: Buscar y avisos =======================
    Item {
        id: izquierda
        x: 14
        y: islas.yIsla
        height: islas.alto
        width: buscar.width + 10 + islas.alto
        onWidthChanged: retrasoMascara.restart()

        CristalLiquido {
            anchors.fill: parent
            oscuro: islas.oscuro
            origenX: izquierda.x
            origenY: islas.origenY + izquierda.y
            formas: [Qt.rect(0, 4, buscar.width, islas.alto - 8), Qt.rect(buscar.width + 10, 0, islas.alto, islas.alto)]
            radios: [(islas.alto - 8) / 2, islas.alto / 2, 0]
            union_: 10
        }

        Item {
            id: buscar
            width: 210
            height: islas.alto
            Rectangle {
                anchors.fill: parent; anchors.topMargin: 4; anchors.bottomMargin: 4
                radius: height / 2
                color: zonaBuscar.containsMouse ? islas.resalte : "transparent"
            }
            Canvas {
                id: lupa
                x: 20; anchors.verticalCenter: parent.verticalCenter
                width: 18; height: 18
                property color c: islas.tinta
                onCChanged: requestPaint()
                onPaint: {
                    var g = getContext("2d"); g.reset()
                    g.strokeStyle = c; g.lineWidth = 2; g.lineCap = "round"
                    g.beginPath(); g.arc(7.5, 7.5, 5.5, 0, Math.PI * 2); g.stroke()
                    g.beginPath(); g.moveTo(11.6, 11.6); g.lineTo(16, 16); g.stroke()
                }
            }
            Text {
                anchors.left: lupa.right; anchors.leftMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                text: "Buscar"
                color: islas.tintaSuave
                font.pixelSize: 14
            }
            MouseArea {
                id: zonaBuscar
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: shellBackend.toggleLauncher()
            }
        }

        Item {
            id: avisos
            x: buscar.width + 10
            width: islas.alto; height: islas.alto
            Rectangle {
                anchors.centerIn: parent
                width: parent.width - 12; height: width; radius: width / 2
                color: shellBackend.notificationCenterVisible || zonaAvisos.containsMouse ? islas.resalte : "transparent"
            }
            Canvas {
                anchors.centerIn: parent
                width: 20; height: 22
                property color c: islas.tinta
                onCChanged: requestPaint()
                onPaint: {
                    var g = getContext("2d"); g.reset()
                    g.fillStyle = c
                    g.beginPath()
                    g.moveTo(3, 16); g.lineTo(3, 9)
                    g.arc(10, 9, 7, Math.PI, 0)
                    g.lineTo(17, 16); g.lineTo(19, 18); g.lineTo(1, 18); g.closePath(); g.fill()
                    g.beginPath(); g.arc(10, 19.5, 2.5, 0, Math.PI); g.fill()
                }
            }
            Rectangle {
                visible: shellBackend.unreadNotificationCount > 0
                x: parent.width / 2 + 3; y: parent.height / 2 - 17
                width: Math.max(16, cuenta.implicitWidth + 8); height: 16; radius: 8
                color: "#ff453a"
                Text {
                    id: cuenta
                    anchors.centerIn: parent
                    text: shellBackend.unreadNotificationCount > 9 ? "9+" : shellBackend.unreadNotificationCount
                    color: "white"; font.pixelSize: 10; font.bold: true
                }
            }
            MouseArea {
                id: zonaAvisos
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: shellBackend.toggleNotificationCenter()
            }
        }
    }

    // ======================= Derecha: bandeja =======================
    Item {
        id: derecha
        y: islas.yIsla
        height: islas.alto
        x: islas.width - 14 - width
        width: fila.width + 20
        onWidthChanged: retrasoMascara.restart()
        onXChanged: retrasoMascara.restart()

        CristalLiquido {
            anchors.fill: parent
            oscuro: islas.oscuro
            origenX: derecha.x
            origenY: islas.origenY + derecha.y
            formas: [Qt.rect(0, 0, derecha.width, islas.alto)]
            radios: [islas.alto / 2]
        }

        Row {
            id: fila
            x: 10
            height: islas.alto
            spacing: 6

            // ⌃ iconos de apps en segundo plano (solo si hay alguno)
            Item {
                id: chevron
                visible: islas.elementosBandeja.length > 0
                width: 34; height: islas.alto
                Rectangle {
                    anchors.centerIn: parent
                    width: 32; height: 32; radius: 16
                    color: islas.bandejaAbierta || zonaChevron.containsMouse ? islas.resalte : "transparent"
                }
                Canvas {
                    anchors.centerIn: parent
                    width: 14; height: 8
                    rotation: islas.bandejaAbierta ? 180 : 0
                    Behavior on rotation { NumberAnimation { duration: 160 } }
                    property color c: islas.tinta
                    onCChanged: requestPaint()
                    onPaint: {
                        var g = getContext("2d"); g.reset()
                        g.strokeStyle = c; g.lineWidth = 2; g.lineCap = "round"; g.lineJoin = "round"
                        g.beginPath(); g.moveTo(1.5, 6.5); g.lineTo(7, 1.5); g.lineTo(12.5, 6.5); g.stroke()
                    }
                }
                MouseArea {
                    id: zonaChevron
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: islas.bandejaAbierta = !islas.bandejaAbierta
                }
            }

            // Wi-Fi + Bluetooth + batería: abre el panel de control
            Item {
                id: grupo
                width: estado.width + 26; height: islas.alto
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width; height: Math.min(42, islas.alto - 12); radius: height / 2
                    color: shellBackend.controlCenterVisible ? Qt.rgba(1, 1, 1, islas.oscuro ? 0.22 : 0.5)
                           : zonaGrupo.containsMouse ? islas.resalte : Qt.rgba(1, 1, 1, islas.oscuro ? 0.08 : 0.25)
                    border.width: 1
                    border.color: Qt.rgba(1, 1, 1, islas.oscuro ? 0.14 : 0.45)
                }
                Row {
                    id: estado
                    anchors.centerIn: parent
                    spacing: 14
                    Canvas {   // red: Wi-Fi o cable
                        width: 18; height: 16
                        anchors.verticalCenter: parent.verticalCenter
                        property color c: islas.tinta
                        property bool cable: shellBackend.ethernetConnected
                        onCChanged: requestPaint()
                        onCableChanged: requestPaint()
                        opacity: cable || shellBackend.wifiConnected ? 1 : 0.45
                        onPaint: {
                            var g = getContext("2d"); g.reset()
                            g.strokeStyle = c; g.fillStyle = c; g.lineWidth = 1.8; g.lineCap = "round"
                            if (cable) {
                                g.strokeRect(5, 1.5, 8, 6); g.beginPath()
                                g.moveTo(9, 7.5); g.lineTo(9, 11); g.moveTo(3, 11); g.lineTo(15, 11)
                                g.moveTo(3, 11); g.lineTo(3, 14); g.moveTo(15, 11); g.lineTo(15, 14); g.stroke()
                                return
                            }
                            for (var i = 0; i < 2; i++) {
                                g.beginPath(); g.arc(9, 14, 5.5 + i * 5, -Math.PI * 0.75, -Math.PI * 0.25); g.stroke()
                            }
                            g.beginPath(); g.arc(9, 14, 1.7, 0, Math.PI * 2); g.fill()
                        }
                    }
                    Canvas {   // Bluetooth
                        width: 12; height: 18
                        anchors.verticalCenter: parent.verticalCenter
                        opacity: shellBackend.bluetoothEnabled ? 1 : 0.4
                        property color c: islas.tinta
                        onCChanged: requestPaint()
                        onPaint: {
                            var g = getContext("2d"); g.reset()
                            g.strokeStyle = c; g.lineWidth = 1.7; g.lineCap = "round"; g.lineJoin = "round"
                            g.beginPath(); g.moveTo(1.5, 5); g.lineTo(10, 13); g.lineTo(6, 16.5); g.lineTo(6, 1.5)
                            g.lineTo(10, 5); g.lineTo(1.5, 13); g.stroke()
                        }
                    }
                    Item {     // batería
                        visible: shellBackend.hasBattery
                        width: 26; height: 14
                        anchors.verticalCenter: parent.verticalCenter
                        readonly property bool baja: shellBackend.batteryPercent <= 15 && !shellBackend.isCharging
                        Rectangle {
                            width: 23; height: 13; radius: 4
                            color: "transparent"; border.width: 1.5; border.color: islas.tinta
                            Rectangle {
                                x: 2.5; y: 2.5; height: 8; radius: 2
                                width: Math.max(2, 18 * shellBackend.batteryPercent / 100)
                                color: parent.parent.baja ? "#ff453a" : shellBackend.isCharging ? "#30d158" : islas.tinta
                            }
                        }
                        Rectangle { x: 23.5; y: 4.5; width: 2; height: 4; radius: 1; color: islas.tinta }
                    }
                }
                MouseArea {
                    id: zonaGrupo
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: shellBackend.toggleControlCenter()
                }
            }

            // Reloj: abre el calendario
            Item {
                width: Math.max(hora.implicitWidth, fecha.implicitWidth) + 24; height: islas.alto
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width; height: Math.min(46, islas.alto - 10); radius: 14
                    color: shellBackend.calendarioVisible || zonaReloj.containsMouse ? islas.resalte : "transparent"
                }
                Text {
                    id: hora
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.verticalCenter; anchors.bottomMargin: -1
                    text: Qt.formatTime(islas.ahora, "HH:mm")
                    color: islas.tinta
                    font.pixelSize: 15; font.weight: Font.DemiBold
                }
                Text {
                    id: fecha
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.verticalCenter; anchors.topMargin: 1
                    text: Qt.locale().toString(islas.ahora, "ddd d MMM").replace(/\./g, "")
                    color: islas.tintaSuave
                    font.pixelSize: 11
                }
                MouseArea {
                    id: zonaReloj
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: shellBackend.toggleCalendario()
                }
            }

            // Mostrar el escritorio (Win+D): otro clic devuelve las ventanas
            Item {
                width: 16; height: islas.alto
                Rectangle {
                    anchors.centerIn: parent
                    width: 6; height: islas.alto * 0.5; radius: 3
                    color: zonaEscritorio.containsMouse ? islas.tinta : islas.tintaSuave
                    opacity: zonaEscritorio.containsMouse ? 0.9 : 0.55
                }
                MouseArea {
                    id: zonaEscritorio
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: windowTracker.mostrarEscritorio()
                }
            }
        }
    }

    // ======================= Desglose de la bandeja =======================
    Item {
        id: popBandeja
        readonly property int columnas: Math.min(4, Math.max(1, islas.elementosBandeja.length))
        width: Math.max(190, columnas * 44 + 24)
        height: Math.ceil(islas.elementosBandeja.length / columnas) * 44 + 46
        x: Math.min(islas.width - 14 - width, derecha.x + chevron.x + 10 + chevron.width / 2 - width / 2)
        y: islas.yIsla - height - 16
        visible: islas.bandejaAbierta
        opacity: islas.bandejaAbierta ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 140 } }
        onXChanged: retrasoMascara.restart()
        onHeightChanged: retrasoMascara.restart()

        // La gota sale de la isla: forma + cuello hasta el ⌃
        CristalLiquido {
            x: 0; y: 0
            width: popBandeja.width; height: popBandeja.height + 16
            oscuro: islas.oscuro
            origenX: popBandeja.x
            origenY: islas.origenY + popBandeja.y
            readonly property real cx: derecha.x + chevron.x + 10 + chevron.width / 2 - popBandeja.x
            formas: [Qt.rect(0, 0, popBandeja.width, popBandeja.height), Qt.rect(cx - 9, popBandeja.height + 2, 18, 18)]
            radios: [24, 9, 0]
            union_: 14
        }
        Text {
            x: 14; y: 12
            text: "Apps en segundo plano"
            color: islas.tintaSuave
            font.pixelSize: 11
        }
        Grid {
            x: 12; y: 34
            columns: popBandeja.columnas
            spacing: 0
            Repeater {
                model: islas.elementosBandeja
                delegate: Item {
                    required property var modelData
                    width: 44; height: 44
                    Rectangle {
                        anchors.centerIn: parent
                        width: 38; height: 38; radius: 12
                        color: zonaElemento.containsMouse ? islas.resalte : "transparent"
                    }
                    Image {
                        anchors.centerIn: parent
                        width: 24; height: 24
                        sourceSize: Qt.size(48, 48)
                        source: modelData.icono
                        smooth: true
                    }
                    MouseArea {
                        id: zonaElemento
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        cursorShape: Qt.PointingHandCursor
                        onClicked: (raton) => {
                            var p = mapToGlobal(raton.x, raton.y)
                            if (raton.button === Qt.RightButton) bandeja.menu(modelData.id, p.x, p.y)
                            else bandeja.activar(modelData.id, p.x, p.y)
                            islas.bandejaAbierta = false
                        }
                    }
                    ToolTipInti { texto: modelData.titulo; visible: zonaElemento.containsMouse && texto !== "" }
                }
            }
        }
    }

    // Etiqueta al pasar el ratón por un icono de la bandeja
    component ToolTipInti: Rectangle {
        property string texto: ""
        y: -height - 4
        anchors.horizontalCenter: parent.horizontalCenter
        width: etiqueta.implicitWidth + 16; height: 24; radius: 8
        color: islas.oscuro ? Qt.rgba(0.1, 0.1, 0.12, 0.95) : Qt.rgba(1, 1, 1, 0.97)
        Text { id: etiqueta; anchors.centerIn: parent; text: parent.texto; color: islas.tinta; font.pixelSize: 11 }
    }
}
