import QtQuick
import QtQuick.Window

// Desglose del ⌃ de la isla derecha, en su propia ventana de pantalla completa
// (un clic fuera o Esc lo cierran): los iconos de las apps en segundo plano o,
// tras un clic derecho, el menú de esa app (dbusmenu: Steam, Discord...).
// Es una gota de cristal que baja con un cuello hasta el ⌃.
Item {
    id: raiz
    anchors.fill: parent

    property real chevronX: width - 200       // centro del ⌃ (lo da Islas)

    TitanTheme { id: tema }
    readonly property bool oscuro: tema.isDark
    readonly property color tinta: oscuro ? "white" : "#1d1d1f"
    readonly property color tintaSuave: oscuro ? Qt.rgba(1, 1, 1, 0.62) : Qt.rgba(0, 0, 0, 0.55)
    readonly property color resalte: oscuro ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(0, 0, 0, 0.07)

    readonly property int altoIsla: { prefs.version; return Math.max(28, Math.min(64, prefs.i("Dock/tamano"))) + 22 }
    readonly property real yIsla: height - altoIsla - 8

    readonly property var elementos: bandeja.elementos
    readonly property bool conMenu: bandeja.menuEntradas.length > 0
    // Submenús: se entra en ellos y «Atrás» vuelve
    property var pila: []
    readonly property var entradas: pila.length > 0 ? pila[pila.length - 1].hijos : bandeja.menuEntradas
    Connections {
        target: bandeja
        function onAbiertaCambiada() { raiz.pila = [] }
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onClicked: bandeja.cerrar()
    }
    Item {
        focus: true
        Keys.onEscapePressed: {
            if (raiz.pila.length > 0) raiz.pila = raiz.pila.slice(0, -1)
            else bandeja.cerrar()
        }
    }

    Item {
        id: caja
        readonly property int columnas: Math.min(4, Math.max(1, raiz.elementos.length))
        width: raiz.conMenu ? Math.max(220, Math.min(340, listaMenu.anchoTexto + 64))
                            : Math.max(190, columnas * 44 + 24)
        height: raiz.conMenu ? listaMenu.height + 46
                             : Math.ceil(raiz.elementos.length / columnas) * 44 + 46
        x: Math.max(14, Math.min(raiz.width - 14 - width, raiz.chevronX - width / 2))
        y: raiz.yIsla - height - 16
        opacity: bandeja.abierta ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: 140 } }

        // Los clics dentro no cierran
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.LeftButton | Qt.RightButton }

        CristalLiquido {
            x: 0; y: 0
            width: caja.width; height: caja.height + 16
            oscuro: raiz.oscuro
            tinte: raiz.oscuro ? Qt.rgba(0.07, 0.08, 0.11, 0.66) : Qt.rgba(0.98, 0.98, 1.0, 0.74)
            origenX: caja.x
            origenY: caja.y
            readonly property real cx: raiz.chevronX - caja.x
            formas: [Qt.rect(0, 0, caja.width, caja.height), Qt.rect(cx - 9, caja.height + 2, 18, 18)]
            radios: [raiz.conMenu ? 18 : 24, 9, 0]
            union_: 14
        }

        // Título: «Apps en segundo plano» o el nombre de la app (con «Atrás»)
        Item {
            x: 8; y: 6
            width: caja.width - 16; height: 26
            Text {
                visible: raiz.pila.length > 0
                anchors.verticalCenter: parent.verticalCenter
                x: 6
                text: "‹"
                color: raiz.tinta
                font.pixelSize: 18
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                x: raiz.pila.length > 0 ? 22 : 6
                width: parent.width - x - 6
                elide: Text.ElideRight
                text: raiz.pila.length > 0 ? raiz.pila[raiz.pila.length - 1].texto
                      : raiz.conMenu ? (bandeja.menuTitulo !== "" ? bandeja.menuTitulo : "Menú")
                      : "Apps en segundo plano"
                color: raiz.tintaSuave
                font.pixelSize: 11
            }
            MouseArea {
                anchors.fill: parent
                enabled: raiz.pila.length > 0
                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                onClicked: raiz.pila = raiz.pila.slice(0, -1)
            }
        }

        // ---- Iconos ----
        Grid {
            visible: !raiz.conMenu
            x: 12; y: 34
            columns: caja.columnas
            Repeater {
                model: raiz.conMenu ? [] : raiz.elementos
                delegate: Item {
                    required property var modelData
                    width: 44; height: 44
                    Rectangle {
                        anchors.centerIn: parent
                        width: 38; height: 38; radius: 12
                        color: zonaElemento.containsMouse ? raiz.resalte : "transparent"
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
                        }
                    }
                    Rectangle {
                        visible: zonaElemento.containsMouse && modelData.titulo !== ""
                        y: -height - 4
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: etiqueta.implicitWidth + 16; height: 24; radius: 8
                        color: raiz.oscuro ? Qt.rgba(0.1, 0.1, 0.12, 0.95) : Qt.rgba(1, 1, 1, 0.97)
                        Text { id: etiqueta; anchors.centerIn: parent; text: modelData.titulo; color: raiz.tinta; font.pixelSize: 11 }
                    }
                }
            }
        }

        // ---- Menú de la app ----
        Column {
            id: listaMenu
            visible: raiz.conMenu
            x: 8; y: 36
            width: caja.width - 16
            FontMetrics { id: medida; font.pixelSize: 13 }
            readonly property real anchoTexto: {
                var m = 0
                var l = raiz.conMenu ? raiz.entradas : []
                for (var i = 0; i < l.length; i++)
                    m = Math.max(m, medida.advanceWidth(l[i].texto) + (l[i].hijos.length > 0 ? 20 : 0))
                return m
            }
            Repeater {
                model: raiz.conMenu ? raiz.entradas : []
                delegate: Item {
                    required property var modelData
                    readonly property bool sep: modelData.sep
                    readonly property bool sub: modelData.hijos.length > 0
                    width: listaMenu.width
                    height: sep ? 9 : 32
                    Rectangle {
                        visible: parent.sep
                        anchors.centerIn: parent
                        width: parent.width - 16; height: 1
                        color: raiz.oscuro ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(0, 0, 0, 0.10)
                    }
                    Rectangle {
                        visible: !parent.sep
                        anchors.fill: parent
                        radius: 9
                        color: zonaEntrada.containsMouse && modelData.activo ? raiz.resalte : "transparent"
                    }
                    // Marca (casilla o punto) si la entrada se puede activar/desactivar
                    Canvas {
                        visible: !parent.sep && modelData.marca > 0 && modelData.marcado
                        x: 10; anchors.verticalCenter: parent.verticalCenter
                        width: 12; height: 12
                        property color c: raiz.tinta
                        property int marca: modelData.marca
                        onCChanged: requestPaint()
                        onPaint: {
                            var g = getContext("2d"); g.reset()
                            g.strokeStyle = c; g.fillStyle = c; g.lineWidth = 1.8; g.lineCap = "round"; g.lineJoin = "round"
                            if (marca === 2) { g.beginPath(); g.arc(6, 6, 3.2, 0, Math.PI * 2); g.fill(); return }
                            g.beginPath(); g.moveTo(1.5, 6.5); g.lineTo(4.8, 9.8); g.lineTo(10.5, 2.5); g.stroke()
                        }
                    }
                    Text {
                        id: textoEntrada
                        visible: !parent.sep
                        x: 30
                        width: parent.width - x - (parent.sub ? 26 : 10)
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.texto
                        elide: Text.ElideRight
                        color: raiz.tinta
                        opacity: modelData.activo ? 1 : 0.4
                        font.pixelSize: 13
                    }
                    Text {
                        visible: parent.sub
                        anchors.right: parent.right; anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        text: "›"
                        color: raiz.tintaSuave
                        font.pixelSize: 16
                    }
                    MouseArea {
                        id: zonaEntrada
                        anchors.fill: parent
                        enabled: !parent.sep && modelData.activo
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (parent.sub) raiz.pila = raiz.pila.concat([modelData])
                            else bandeja.pulsarMenu(modelData.id)
                        }
                    }
                }
            }
        }
    }
}
