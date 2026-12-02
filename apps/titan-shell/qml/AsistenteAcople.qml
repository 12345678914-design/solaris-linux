import QtQuick

// Asistente de acople: en el hueco que deja una ventana acoplada a media
// pantalla o a un cuarto, las demás ventanas del escritorio para ponerlas al
// lado. El ✕ solo cierra la sugerencia. Ver src/AsistenteAcople.h.
Item {
    id: raiz
    focus: true
    Keys.onEscapePressed: asistenteAcople.cerrar()

    readonly property rect zona: asistenteAcople.zona
    readonly property int columnas: Math.max(1, Math.min(3, Math.floor((zona.width - 40) / 190)))
    TitanTheme { id: theme }
    readonly property color acento: theme.accent

    Rectangle {
        id: panel
        x: raiz.zona.x + 10
        y: raiz.zona.y + 10
        width: raiz.zona.width - 20
        height: raiz.zona.height - 20
        radius: 18
        color: Qt.rgba(0.09, 0.10, 0.13, 0.82)
        border.color: Qt.rgba(1, 1, 1, 0.16)
        border.width: 1
        opacity: asistenteAcople.visible ? 1 : 0
        scale: asistenteAcople.visible ? 1 : 0.97
        Behavior on opacity { NumberAnimation { duration: 140 } }
        Behavior on scale { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }

        Text {
            id: titulo
            anchors { left: parent.left; top: parent.top; leftMargin: 22; topMargin: 18; right: cerrar.left; rightMargin: 10 }
            text: "¿Qué pones a este lado?"
            color: "white"
            font.pixelSize: 15
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        Text {
            anchors { left: titulo.left; top: titulo.bottom; topMargin: 3; right: parent.right; rightMargin: 22 }
            text: "Elige una ventana para llenar el hueco"
            color: Qt.rgba(1, 1, 1, 0.6)
            font.pixelSize: 12
            elide: Text.ElideRight
        }

        // Cerrar: solo quita la sugerencia
        Rectangle {
            id: cerrar
            anchors { right: parent.right; top: parent.top; margins: 14 }
            width: 28; height: 28; radius: 14
            color: zonaCerrar.containsMouse ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(1, 1, 1, 0.08)
            Canvas {
                anchors.centerIn: parent
                width: 10; height: 10
                onPaint: {
                    var c = getContext("2d")
                    c.reset()
                    c.strokeStyle = "white"; c.lineWidth = 1.6; c.lineCap = "round"
                    c.beginPath(); c.moveTo(1, 1); c.lineTo(9, 9); c.moveTo(9, 1); c.lineTo(1, 9); c.stroke()
                }
            }
            MouseArea {
                id: zonaCerrar
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: asistenteAcople.cerrar()
            }
        }

        Flickable {
            anchors { left: parent.left; right: parent.right; top: parent.top; bottom: parent.bottom
                      topMargin: 70; leftMargin: 18; rightMargin: 18; bottomMargin: 18 }
            contentHeight: rejilla.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Grid {
                id: rejilla
                width: parent.width
                columns: raiz.columnas
                spacing: 12
                readonly property real ancho: (width - (columns - 1) * spacing) / columns

                Repeater {
                    model: asistenteAcople.sugerencias
                    delegate: Rectangle {
                        required property var modelData
                        width: rejilla.ancho
                        height: 132
                        radius: 12
                        color: zonaTarjeta.containsMouse ? Qt.rgba(1, 1, 1, 0.14) : Qt.rgba(1, 1, 1, 0.06)
                        border.color: zonaTarjeta.containsMouse ? raiz.acento : Qt.rgba(1, 1, 1, 0.10)
                        border.width: zonaTarjeta.containsMouse ? 2 : 1
                        Behavior on color { ColorAnimation { duration: 100 } }

                        Image {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 20
                            width: 52; height: 52
                            sourceSize: Qt.size(104, 104)
                            source: modelData.icono
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                        }
                        Text {
                            anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 12; bottomMargin: modelData.minimizada ? 26 : 16 }
                            text: modelData.titulo
                            color: "white"
                            font.pixelSize: 12
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                        }
                        Text {
                            visible: modelData.minimizada
                            anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 10 }
                            text: "Minimizada"
                            color: Qt.rgba(1, 1, 1, 0.5)
                            font.pixelSize: 10
                        }
                        MouseArea {
                            id: zonaTarjeta
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: asistenteAcople.elegir(modelData.id)
                        }
                    }
                }
            }
        }
    }
}
