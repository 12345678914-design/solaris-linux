import QtQuick
import QtQuick.Window

// Fondo de cristal líquido para lo que se abre desde una isla (panel de
// control, calendario, avisos): la ventana es una gota que baja con un cuello
// hasta su isla. Va detrás del panel, que deja su fondo transparente.
CristalLiquido {
    id: gota
    property Item panel
    property real talloX: panel ? panel.width / 2 : 0   // dónde baja el cuello (x dentro del panel)
    readonly property real hueco: 16                       // hasta la isla

    x: panel ? panel.x : 0
    y: panel ? panel.y : 0
    width: panel ? panel.width : 0
    height: panel ? panel.height + hueco : 0
    visible: panel && panel.visible && panel.opacity > 0.01
    opacity: panel ? panel.opacity : 0
    scale: panel ? panel.scale : 1
    transformOrigin: panel ? panel.transformOrigin : Item.Center

    TitanTheme { id: tema }
    oscuro: tema.isDark
    tinte: oscuro ? Qt.rgba(0.07, 0.08, 0.11, 0.66) : Qt.rgba(0.98, 0.98, 1.0, 0.74)
    origenX: x
    origenY: y
    radios: [26, 10, 0]
    union_: 16
    formas: [Qt.rect(0, 0, width, panel ? panel.height : 0),
             Qt.rect(Math.max(14, Math.min(width - 34, talloX - 10)), height - hueco - 2, 20, hueco + 2)]
}
