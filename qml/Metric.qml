import QtQuick
import QtQuick.Layouts
Card {
    property string caption
    property string value
    property string hint: ""
    property color valueColor: "#eef5ff"
    implicitHeight: 100
    ColumnLayout {
        anchors.fill: parent; anchors.margins: 14; spacing: 3
        Text { text: caption; color: "#94a7be"; font.pixelSize: 12; font.weight: Font.Medium }
        Text { text: value; color: valueColor; font.pixelSize: 27; font.weight: Font.DemiBold; Layout.fillWidth: true; elide: Text.ElideRight }
        Text { text: hint; color: "#8094af"; font.pixelSize: 11; visible: hint.length > 0 }
    }
}
