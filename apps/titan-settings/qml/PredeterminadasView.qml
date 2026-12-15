// Ajustes > Aplicaciones predeterminadas: con qué app se abre cada cosa.
import QtQuick

PaginaAjustes {
    id: vista
    titulo: "Aplicaciones predeterminadas"

    Component.onCompleted: { predeterminadas.recargar(); leerPaquetes() }

    Grupo {
        etiqueta: "Abrir con"
        nota: "Lo que elijas aquí se usa al hacer doble clic en un archivo o al pulsar un enlace. Solo cambia para tu cuenta. Para un archivo suelto, usa clic derecho › Abrir con."
        Repeater {
            model: predeterminadas.tipos
            delegate: Fila {
                required property var modelData
                required property int index
                separador: index < predeterminadas.tipos.length - 1
                titulo: modelData.simbolo + "  " + modelData.nombre
                detalle: modelData.detalle
                Desplegable {
                    anchors.verticalCenter: parent.verticalCenter
                    ancho: 260
                    habilitado: modelData.opciones.length > 0
                    opciones: modelData.opciones.length > 0 ? modelData.opciones : [{ valor: "", texto: "Ninguna app instalada" }]
                    valor: modelData.actual
                    onElegido: (v) => { if (v !== "") predeterminadas.elegir(modelData.id, v) }
                }
            }
        }
    }

    // Lo que no va en la ISO (lista de titan-componente): se vuelve a leer al
    // terminar una instalación (sistema.ocupado vuelve a "").
    property var paquetes: []
    function leerPaquetes() { vista.paquetes = sistema.paquetesApps() }
    Connections {
        target: sistema
        function onCambiado() { if (sistema.ocupado === "" && vista.esperando) { vista.esperando = false; vista.leerPaquetes(); predeterminadas.recargar() } }
    }
    property bool esperando: false

    Grupo {
        etiqueta: "Añadir aplicaciones"
        nota: "Lo que no marcaste al instalar Inti OS. Se descarga de Internet y pide la contraseña de administrador."
        Repeater {
            model: vista.paquetes
            delegate: Fila {
                required property var modelData
                required property int index
                separador: index < vista.paquetes.length - 1
                titulo: modelData.nombre
                detalle: modelData.descripcion
                Boton {
                    anchors.verticalCenter: parent.verticalCenter
                    texto: modelData.instalado ? "Instalada" : (sistema.ocupado === "componente" && vista.esperando ? "Instalando…" : "Instalar")
                    habilitado: !modelData.instalado && sistema.ocupado === ""
                    onPulsado: { vista.esperando = true; sistema.instalarComponente(modelData.id) }
                }
            }
        }
    }

    Grupo {
        etiqueta: "¿Falta alguna?"
        nota: "Si una app no sale en la lista, instálala desde la App Store: aparecerá aquí sola."
    }
}
