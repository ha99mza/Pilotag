import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    objectName: "mainWindow"
    width: 1024; height: 600
    minimumWidth: 1024; minimumHeight: 600
    visible: true
    visibility: launchFullscreen ? Window.FullScreen : Window.Windowed
    title: "Pilotage · GPT-9803"
    color: "#0c1728"
    font.family: Qt.platform.os === "windows" ? "Segoe UI" : "Noto Sans"
    font.pixelSize: 14
    palette.window: "#142237"
    palette.windowText: "#edf4ff"
    palette.base: "#0e1a2b"
    palette.text: "#edf4ff"
    palette.placeholderText: "#8da3be"
    palette.button: "#23364e"
    palette.buttonText: "#edf4ff"
    palette.highlight: "#38c9a5"
    palette.highlightedText: "#082b23"
    palette.mid: "#3b526e"
    property int pageIndex: 0
    property var titles: ["Test", "Historique", "Réglages", "Commandes et diagnostic"]
    property var subtitles: ["Identifier l’objet, puis lancer un essai tracé.", "Retrouver, examiner et exporter les essais.", "Configurer le testeur et le poste de travail.", "Explorer le protocole et suivre la liaison série."]
    onClosing: function(close) {
        if (backend.state.active) { close.accepted = false; closeDialog.open() }
    }
    Shortcut { sequence: "F11"; onActivated: window.visibility = window.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen }
    Dialog {
        id: closeDialog; anchors.centerIn: parent; width: 480; modal: true
        title: "Essai toujours actif ou incertain"
        standardButtons: Dialog.Ok
        Label { width: parent.width; wrapMode: Text.WordWrap; text: "Demandez l’arrêt et attendez TEST OFF avant de fermer. Si la liaison est perdue, utilisez STOP physique, reconnectez le même testeur et vérifiez son état." }
    }
    Rectangle {
        id: sidebar; width: 180; anchors.top: parent.top; anchors.bottom: parent.bottom
        color: "#101e31"
        Rectangle { width: 4; height: 30; x: 20; y: 27; color: "#48d9b3"; radius: 2 }
        Text { x: 35; y: 24; text: "PILOTAGE"; font.pixelSize: 20; font.weight: Font.Bold; font.letterSpacing: 1; color: "#eff6ff" }
        Text { x: 35; y: 51; text: "BANC ÉLECTRIQUE"; font.pixelSize: 10; font.letterSpacing: 1; color: "#839bb9" }
        Column {
            x: 12; y: 104; width: parent.width - 24; spacing: 7
            Repeater {
                model: ["Test", "Historique", "Réglages", "Commandes\net diagnostic"]
                delegate: Button {
                    required property int index
                    required property string modelData
                    objectName: "nav" + index
                    width: parent.width; height: index === 3 ? 62 : 50
                    onClicked: window.pageIndex = index
                    contentItem: RowLayout {
                        spacing: 12
                        Text { text: ["01", "02", "03", "04"][index]; color: window.pageIndex === index ? "#58e1bd" : "#637c9d"; font.pixelSize: 12 }
                        Text { text: modelData; color: window.pageIndex === index ? "#f5faff" : "#a0b2ca"; font.pixelSize: 14; font.weight: Font.DemiBold; Layout.fillWidth: true }
                    }
                    leftPadding: 13; rightPadding: 9
                    background: Rectangle { radius: 8; color: window.pageIndex === index ? "#233b50" : parent.hovered ? "#192b40" : "transparent"; border.color: parent.activeFocus ? "#58e1bd" : "transparent" }
                }
            }
        }
        Column {
            anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 20; spacing: 8
            Rectangle { width: 140; height: 1; color: "#2b3b51" }
            Text { text: "GW INSTEK"; font.pixelSize: 11; color: "#7891af"; font.letterSpacing: 1 }
            Text { text: "GPT-9803"; font.pixelSize: 21; color: "#dce8f7"; font.weight: Font.DemiBold }
            Text { text: backend.state.simulated ? "SIMULATEUR ACTIF" : "POSTE LOCAL"; color: backend.state.simulated ? "#f0be70" : "#65d2b6"; font.pixelSize: 10; font.letterSpacing: 0.7 }
            Text { text: "v1.0  ·  F11 plein écran"; color: "#7891af"; font.pixelSize: 10 }
        }
    }
    Item {
        anchors.left: sidebar.right; anchors.right: parent.right; anchors.top: parent.top; anchors.bottom: parent.bottom
        Item {
            id: heading; height: 84; anchors.left: parent.left; anchors.right: parent.right
            Column {
                x: 22; y: 18; spacing: 3
                Text { text: window.titles[window.pageIndex]; font.pixelSize: 25; font.weight: Font.DemiBold; color: "#f1f6ff" }
                Text { text: window.subtitles[window.pageIndex]; font.pixelSize: 12; color: "#899fb9" }
            }
            Rectangle {
                anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 22
                width: 128; height: 30; radius: 15; color: backend.state.identified ? "#143e37" : "#362e23"
                Text { anchors.centerIn: parent; text: backend.state.identified ? "●  Identifié" : "●  Déconnecté"; font.pixelSize: 12; color: backend.state.identified ? "#69e3c3" : "#efc185" }
            }
        }
        StackLayout {
            id: pages; anchors.left: parent.left; anchors.right: parent.right; anchors.top: heading.bottom; anchors.bottom: notification.top
            anchors.leftMargin: 22; anchors.rightMargin: 22; anchors.bottomMargin: 12
            currentIndex: window.pageIndex
            TestPage { }
            HistoryPage { }
            SettingsPage { }
            DiagnosticPage { }
        }
        Rectangle {
            id: notification; anchors.bottom: footer.top; anchors.left: parent.left; anchors.right: parent.right
            height: backend.message.length ? 46 : 0; color: "#17283e"; clip: true
            Text { anchors.fill: parent; anchors.leftMargin: 22; anchors.rightMargin: 22; verticalAlignment: Text.AlignVCenter; text: backend.message; color: "#bfcee1"; font.pixelSize: 12; wrapMode: Text.WordWrap; maximumLineCount: 2; elide: Text.ElideRight }
        }
        Rectangle {
            id: footer; height: 76; anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; color: "#122137"
            Rectangle { width: parent.width; height: 1; color: "#2b3d55" }
            RowLayout {
                anchors.fill: parent; anchors.margins: 16; spacing: 14
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 3
                    Text { text: backend.state.statusLabel; color: backend.state.active ? "#efc277" : "#dfebfa"; font.pixelSize: 15; font.weight: Font.DemiBold }
                    Text { text: (backend.state.simulated ? "SIMULATEUR" : backend.state.connection + " · " + (backend.state.port || "port non choisi")) + " · " + backend.state.physical + " · " + backend.state.storage; color: backend.state.storageOk ? "#8fa5bf" : "#ff8b94"; font.pixelSize: 11; Layout.fillWidth: true; elide: Text.ElideRight }
                }
                ActionButton { text: "STOP simulé"; visible: backend.state.simulated && backend.state.active && !backend.state.connected; onClicked: backend.simulatePhysicalStop() }
                ActionButton { objectName: "stopButton"; text: backend.state.status === "STOP_REQUESTED" ? "Arrêt demandé" : "■  Arrêter"; tone: "danger"; implicitWidth: 154; enabled: backend.state.active; onClicked: backend.stop() }
            }
        }
    }
}
