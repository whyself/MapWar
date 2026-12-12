import QtQuick

Item {
    id: icon
    required property int number
    property bool relic: false
    clip: true
    height: width
    Image {
        source: icon.relic ? "../assets/eclipse/relics.png" : "../assets/eclipse/sigils.png"
        width: parent.width * 3
        readonly property int row: Math.floor(icon.number / 3)
        // Hand-painted atlas rows end at source scanlines 389, 795 and 1254.
        readonly property int rowStart: icon.relic ? [0, 389, 795][row] : 0
        height: icon.relic ? parent.height * 1254 / [389, 406, 459][row] : parent.height * 2
        x: -(icon.number % 3) * parent.width
        y: icon.relic ? -height * rowStart / 1254 : -row * parent.height
        mipmap: true
    }
}
