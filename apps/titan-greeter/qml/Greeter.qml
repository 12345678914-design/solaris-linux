import QtQuick
import QtQuick.Window
import QtQuick.Controls

// Pantalla de inicio de sesion de Inti OS, diseno «Tarjeta de cristal» (el
// mismo que la pantalla de bloqueo, disenos/pantalla-bloqueo/03): hora arriba
// a la izquierda, energia arriba a la derecha y una tarjeta de cristal en el
// centro. Con varias cuentas la tarjeta se abre: la lista a la izquierda (la
// elegida en azul, un punto verde si tiene la sesion abierta) y la cuenta
// elegida con su contrasena a la derecha.
Window {
    id: ventana
    visible: true
    visibility: Window.FullScreen
    width: 1280
    height: 800
    color: "#08090d"
    title: "Inti OS"

    property string elegido: ""
    property bool hayError: false
    property string textoError: ""
    property bool panelAbierto: false

    // La cuenta elegida ya tiene la sesion abierta (bloqueada): se vuelve a
    // ella en vez de entrar dos veces.
    readonly property bool conSesion: elegido !== "" && sistema.sesiones[elegido] !== undefined
    readonly property bool varias: usuarios.usuarios.length > 1
    // «Ana y Luis tienen la sesión abierta»
    readonly property string textoSesiones: {
        var l = usuarios.usuarios, n = []
        for (var i = 0; i < l.length; ++i)
            if (sistema.sesiones[l[i].usuario] !== undefined) n.push(l[i].nombre.split(" ")[0])
        if (n.length === 0) return ""
        if (n.length === 1) return n[0] + " tiene la sesión abierta"
        return n.slice(0, -1).join(", ") + " y " + n[n.length - 1] + " tienen la sesión abierta"
    }
    readonly property var cuenta: {
        var l = usuarios.usuarios
        for (var i = 0; i < l.length; ++i)
            if (l[i].usuario === elegido) return l[i]
        return null
    }

    function elegir(usuario) {
        elegido = usuario
        hayError = false
        clave.text = ""
        clave.forceActiveFocus()
    }

    function entrar() {
        if (!cuenta || greetd.ocupado) return
        if (conSesion) { volver(); return }
        hayError = false
        greetd.entrar(elegido, clave.text)
    }

    function volver() {
        if (!sistema.irASesion(elegido)) {
            textoError = "No se pudo volver a esa sesión"
            hayError = true
        }
    }

    function colorDe(nombre) {
        var colores = ["#0a84ff", "#30d158", "#ff9f0a", "#bf5af2", "#ff375f", "#64d2ff", "#ffd60a"]
        var h = 0
        for (var i = 0; i < nombre.length; ++i) h = (h * 31 + nombre.charCodeAt(i)) % 997
        return colores[h % colores.length]
    }

    Component.onCompleted: {
        var l = usuarios.usuarios
        var ultimo = sistema.ultimoUsuario
        var elegible = l.length > 0 ? l[0].usuario : ""
        for (var i = 0; i < l.length; ++i)
            if (l[i].usuario === ultimo) elegible = ultimo
        // Al cambiar de usuario, se propone una cuenta que no este ya dentro
        if (sistema.modoCambio && sistema.sesiones[elegible] !== undefined) {
            for (var j = 0; j < l.length; ++j)
                if (sistema.sesiones[l[j].usuario] === undefined) { elegible = l[j].usuario; break }
        }
        elegir(elegible)
    }

    // Las sesiones se abren y cierran mientras esta pantalla espera
    Timer {
        interval: 3000
        repeat: true
        running: true
        onTriggered: sistema.actualizarSesiones()
    }

    Connections {
        target: greetd
        function onFallo(mensaje) {
            ventana.textoError = mensaje
            ventana.hayError = true
            clave.text = ""
            sacudida.restart()
            clave.forceActiveFocus()
        }
        function onSesionLista() {
            sistema.recordarUsuario(ventana.elegido)
        }
    }

    // ── Fondo: nítido, como la pantalla de bloqueo ───────────────────────
    Image {
        anchors.fill: parent
        source: sistema.fondo.length > 0 ? "file://" + sistema.fondo : ""
        sourceSize: Qt.size(ventana.width, ventana.height)
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }
    Rectangle {
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: parent.height * 0.42
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0.30) }
            GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.0) }
        }
    }
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: parent.height * 0.45
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0.0) }
            GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.42) }
        }
    }

    // ── Reloj ────────────────────────────────────────────────────────────
    Column {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.topMargin: 44
        anchors.leftMargin: 64
        spacing: -4
        Text {
            id: hora
            color: "#ffffff"
            font.pixelSize: Math.round(Math.min(ventana.height * 0.11, 88))
            font.weight: Font.Bold
            font.letterSpacing: -2
            style: Text.Raised
            styleColor: Qt.rgba(0, 0, 0, 0.18)
        }
        Text {
            id: fecha
            leftPadding: 4
            color: "#e2e6f0"
            font.pixelSize: 19
            font.weight: Font.Medium
            style: Text.Raised
            styleColor: Qt.rgba(0, 0, 0, 0.18)
        }
        Timer {
            interval: 1000; running: true; repeat: true; triggeredOnStart: true
            onTriggered: {
                var ahora = new Date()
                hora.text = Qt.formatTime(ahora, "hh:mm")
                var f = ahora.toLocaleDateString(Qt.locale("es_ES"), "dddd, d 'de' MMMM")
                fecha.text = f.charAt(0).toUpperCase() + f.slice(1)
            }
        }
    }

    // ── La tarjeta de cristal ────────────────────────────────────────────
    Rectangle {
        id: tarjeta
        readonly property real anchoCuenta: 320
        width: (ventana.varias ? listaCuentas.width + 1 : 0) + anchoCuenta
        height: Math.max(columnaCuenta.implicitHeight + 56, ventana.varias ? listaCuentas.implicitHeight + 36 : 0)
        y: (parent.height - height) / 2 + 20
        property real desvio: 0
        x: (parent.width - width) / 2 + desvio
        radius: 24
        border.color: Qt.rgba(1, 1, 1, 0.22)
        border.width: 1
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(0.14, 0.15, 0.19, 0.74) }
            GradientStop { position: 1.0; color: Qt.rgba(0.06, 0.07, 0.10, 0.70) }
        }

        // Lista de cuentas (solo si hay más de una)
        Column {
            id: listaCuentas
            visible: ventana.varias
            x: 14
            y: 18
            width: 230
            spacing: 6
            Repeater {
                model: usuarios.usuarios
                Rectangle {
                    readonly property bool elegida: modelData.usuario === ventana.elegido
                    width: listaCuentas.width
                    height: 44
                    radius: 10
                    color: elegida ? "#0a84ff" : (filaRaton.containsMouse ? Qt.rgba(1, 1, 1, 0.12) : "transparent")
                    Rectangle {
                        id: miniAvatar
                        x: 10
                        anchors.verticalCenter: parent.verticalCenter
                        width: 28; height: 28; radius: 14
                        color: ventana.colorDe(modelData.nombre)
                        border.color: Qt.rgba(1, 1, 1, 0.5)
                        border.width: elegida ? 1.5 : 0
                        Text { anchors.centerIn: parent; text: modelData.nombre.charAt(0).toUpperCase(); color: "#ffffff"; font.pixelSize: 13; font.bold: true }
                        // Sesión abierta
                        Rectangle {
                            visible: sistema.sesiones[modelData.usuario] !== undefined
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.margins: -2
                            width: 11; height: 11; radius: 5.5
                            color: "#30d158"
                            border.color: "#ffffff"
                            border.width: 1.5
                        }
                    }
                    Text {
                        anchors.left: miniAvatar.right
                        anchors.leftMargin: 12
                        anchors.right: parent.right
                        anchors.rightMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.nombre
                        elide: Text.ElideRight
                        color: "#ffffff"
                        font.pixelSize: 13
                        font.weight: elegida ? Font.DemiBold : Font.Normal
                    }
                    MouseArea {
                        id: filaRaton
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: ventana.elegir(modelData.usuario)
                    }
                }
            }
        }
        Rectangle {
            visible: ventana.varias
            x: listaCuentas.x + listaCuentas.width + 14
            y: 18
            width: 1
            height: parent.height - 36
            color: Qt.rgba(1, 1, 1, 0.16)
        }

        Column {
            id: columnaCuenta
            x: ventana.varias ? listaCuentas.x + listaCuentas.width + 15 : 0
            y: 28
            width: tarjeta.anchoCuenta
            spacing: 12

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 88; height: 88; radius: 44
                color: ventana.cuenta ? ventana.colorDe(ventana.cuenta.nombre) : "#1e2433"
                border.color: "#0a84ff"
                border.width: 3
                Text {
                    anchors.centerIn: parent
                    text: ventana.cuenta ? ventana.cuenta.nombre.charAt(0).toUpperCase() : "?"
                    color: "#ffffff"
                    font.pixelSize: 40
                    font.bold: true
                }
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: ventana.cuenta ? ventana.cuenta.nombre : "No hay cuentas en este sistema"
                color: "#ffffff"
                font.pixelSize: 18
                font.bold: true
            }

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 250
                height: 36
                radius: 12
                visible: ventana.cuenta !== null && !ventana.conSesion
                color: Qt.rgba(1, 1, 1, 0.12)
                border.color: ventana.hayError ? "#ff453a" : (clave.activeFocus ? "#0a84ff" : Qt.rgba(1, 1, 1, 0.24))
                border.width: clave.activeFocus || ventana.hayError ? 1.5 : 1

                TextField {
                    id: clave
                    anchors.left: parent.left
                    anchors.leftMargin: 14
                    anchors.right: flecha.left
                    anchors.verticalCenter: parent.verticalCenter
                    echoMode: TextInput.Password
                    placeholderText: greetd.ocupado ? "Entrando…" : "Contraseña"
                    enabled: !greetd.ocupado
                    color: "#ffffff"
                    placeholderTextColor: Qt.rgba(1, 1, 1, 0.45)
                    font.pixelSize: 13
                    background: null
                    focus: true
                    onTextChanged: if (text.length > 0) ventana.hayError = false
                    onAccepted: ventana.entrar()
                }

                Rectangle {
                    id: flecha
                    anchors.right: parent.right
                    anchors.rightMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    width: 26; height: 26; radius: 13
                    color: flechaRaton.pressed ? "#0062cc" : (clave.text.length > 0 ? "#0a84ff" : Qt.rgba(1, 1, 1, 0.2))
                    Image { anchors.centerIn: parent; width: 15; height: 15; source: "qrc:/icons/simbolos/flecha.svg"; sourceSize: Qt.size(30, 30) }
                    MouseArea {
                        id: flechaRaton
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: ventana.entrar()
                    }
                }
            }

            // Cuenta con la sesion abierta: volver a ella (pide su contrasena
            // en su pantalla de bloqueo, que sigue puesta)
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: ventana.conSesion
                width: volverTexto.implicitWidth + 36
                height: 36
                radius: 18
                color: volverRaton.pressed ? "#0062cc" : (volverRaton.containsMouse ? "#2b95ff" : "#0a84ff")
                Text {
                    id: volverTexto
                    anchors.centerIn: parent
                    text: "Volver a su sesión"
                    color: "#ffffff"
                    font.pixelSize: 13
                    font.bold: true
                }
                MouseArea {
                    id: volverRaton
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: ventana.volver()
                }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: ventana.conSesion
                text: "La sesión ya está abierta"
                color: "#ffffff"
                font.pixelSize: 12
                font.bold: true
                style: Text.Raised
                styleColor: Qt.rgba(0, 0, 0, 0.45)
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 300
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: ventana.textoError
                color: "#ff453a"
                font.pixelSize: 12
                font.bold: true
                opacity: ventana.hayError ? 1 : 0
                Behavior on opacity { NumberAnimation { duration: 150 } }
            }

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: ventana.varias && ventana.textoSesiones !== ""
                spacing: 6
                Rectangle { anchors.verticalCenter: parent.verticalCenter; width: 7; height: 7; radius: 3.5; color: "#30d158" }
                Text { text: ventana.textoSesiones; color: Qt.rgba(1, 1, 1, 0.75); font.pixelSize: 11 }
            }
        }
    }

    SequentialAnimation {
        id: sacudida
        NumberAnimation { target: tarjeta; property: "desvio"; to: -14; duration: 50 }
        NumberAnimation { target: tarjeta; property: "desvio"; to: 14; duration: 50 }
        NumberAnimation { target: tarjeta; property: "desvio"; to: -9; duration: 50 }
        NumberAnimation { target: tarjeta; property: "desvio"; to: 9; duration: 50 }
        NumberAnimation { target: tarjeta; property: "desvio"; to: 0; duration: 40 }
    }

    // ── Pie: usuarios y grupos, energia ──────────────────────────────────
    Rectangle {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: 28
        width: gestionTexto.implicitWidth + 30
        height: 34
        radius: 17
        visible: usuarios.gestionDisponible
        color: gestionRaton.containsMouse ? Qt.rgba(1, 1, 1, 0.28) : Qt.rgba(1, 1, 1, 0.16)
        border.color: Qt.rgba(1, 1, 1, 0.30)
        Row {
            id: gestionTexto
            anchors.centerIn: parent
            spacing: 8
            Image { anchors.verticalCenter: parent.verticalCenter; width: 17; height: 17; source: "qrc:/icons/simbolos/usuarios.svg"; sourceSize: Qt.size(34, 34) }
            Text { anchors.verticalCenter: parent.verticalCenter; text: "Usuarios y grupos"; color: "#ffffff"; font.pixelSize: 13 }
        }
        MouseArea {
            id: gestionRaton
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: { usuarios.recargar(); ventana.panelAbierto = true }
        }
    }

    Row {
        id: pieEnergia
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.topMargin: 30
        anchors.rightMargin: 30
        spacing: 18

        Repeater {
            model: [
                { icono: "qrc:/icons/simbolos/reposo.svg", texto: "Reposo", accion: "suspender" },
                { icono: "qrc:/icons/simbolos/reiniciar.svg", texto: "Reiniciar", accion: "reiniciar" },
                { icono: "qrc:/icons/simbolos/apagar.svg", texto: "Apagar", accion: "apagar" }
            ]
            Column {
                spacing: 6
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 40; height: 40; radius: 20
                    color: energiaRaton.containsMouse ? Qt.rgba(1, 1, 1, 0.28) : Qt.rgba(1, 1, 1, 0.16)
                    border.color: Qt.rgba(1, 1, 1, 0.30)
                    Image { anchors.centerIn: parent; width: 20; height: 20; source: modelData.icono; sourceSize: Qt.size(40, 40) }
                    MouseArea {
                        id: energiaRaton
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: sistema[modelData.accion]()
                    }
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: modelData.texto
                    color: "#ffffff"
                    font.pixelSize: 11
                    font.weight: Font.Medium
                    style: Text.Raised
                    styleColor: Qt.rgba(0, 0, 0, 0.45)
                }
            }
        }
    }

    Loader {
        id: cargador
        anchors.fill: parent
        active: ventana.panelAbierto
        source: "qrc:/qml/PanelUsuarios.qml"
        onLoaded: item.forceActiveFocus()
        Connections {
            target: cargador.item
            function onCerrar() {
                ventana.panelAbierto = false
                usuarios.recargar()
                clave.forceActiveFocus()
            }
        }
    }
}
