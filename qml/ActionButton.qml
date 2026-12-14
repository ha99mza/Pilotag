import QtQuick
import QtQuick.Controls

Button {
    id: control
    property string tone: "normal"
    implicitHeight: 44
    implicitWidth: Math.max(108, label.implicitWidth + 28)
    font.pixelSize: 14
    font.weight: Font.DemiBold
    focusPolicy: Qt.StrongFocus
    contentItem: Text {
        id: label
        text: control.text
        font: control.font
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        color: !control.enabled ? "#65758b" : control.tone === "primary" ? "#072b25" : "#f3f7fc"
    }
    background: Rectangle {
        radius: 8
        color: !control.enabled ? "#1b283b" : control.down ? "#34506b" : control.tone === "danger" ? "#b83d48" : control.tone === "primary" ? "#48d9b3" : control.hovered ? "#2a3d55" : "#213149"
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? "#93f4db" : control.tone === "danger" ? "#ed6973" : "#35475e"
    }
}
