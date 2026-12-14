import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: diagnostic
    property var selected: ({})
    property var filtered: backend.catalog.filter(function(c) { return (c.command + " " + c.category).toLowerCase().indexOf(search.text.toLowerCase()) >= 0 })
    function build(query) {
        if (!selected.command) return
        let command = query ? selected.querySyntax : selected.syntax
        command = command.replace("{n}", indexParam.text).replace("{value}", valueParam.text)
        consoleInput.text = command
    }
    RowLayout {
        anchors.fill: parent; spacing: 12
        ColumnLayout {
            Layout.preferredWidth: 225; Layout.maximumWidth: 225; Layout.fillHeight: true; spacing: 9
            TextField { id: search; Layout.fillWidth: true; implicitHeight: 44; placeholderText: "Filtrer le catalogue"; Accessible.name: "Filtre des commandes" }
            Text { text: "69 familles · manuel EH1"; font.pixelSize: 11; color: "#8ba5c2" }
            ListView {
                Layout.fillWidth: true; Layout.fillHeight: true; model: diagnostic.filtered; clip: true; spacing: 4
                ScrollBar.vertical: ScrollBar { }
                delegate: ItemDelegate {
                    required property var modelData
                    width: ListView.view.width; height: 54
                    onClicked: { diagnostic.selected = modelData; indexParam.text = "1"; valueParam.text = modelData.example; diagnostic.build(modelData.query) }
                    contentItem: Column {
                        spacing: 3
                        Text { text: modelData.command; color: modelData.support === "unsupported" ? "#a48b8d" : "#d8e9fb"; font.pixelSize: 12; font.family: "Consolas" }
                        Text { text: modelData.category; color: "#7f9bb9"; font.pixelSize: 10 }
                    }
                    background: Rectangle { radius: 6; color: diagnostic.selected.command === modelData.command ? "#254354" : "#142338"; border.color: parent.activeFocus ? "#68ddbc" : "transparent" }
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 8
            Card {
                Layout.fillWidth: true; Layout.preferredHeight: 154
                ScrollView {
                    anchors.fill: parent; anchors.margins: 11; contentWidth: availableWidth; clip: true
                    ColumnLayout {
                        width: parent.width; spacing: 5
                        Text { text: diagnostic.selected.command || "Sélectionnez une commande"; color: "#dcecfb"; font.family: "Consolas"; font.pixelSize: 16; font.weight: Font.DemiBold }
                        Text { Layout.fillWidth: true; text: diagnostic.selected.command ? diagnostic.selected.compatibility + " · firmware " + (backend.state.firmware || "inconnu") : "Compatibilité firmware à qualifier sur le testeur réel."; color: diagnostic.selected.support === "unsupported" ? "#f09a9d" : "#d8b97e"; font.pixelSize: 11; wrapMode: Text.WordWrap }
                        Text { Layout.fillWidth: true; text: diagnostic.selected.command ? "Paramètres : " + diagnostic.selected.parameters + (diagnostic.selected.index ? " · indice " + diagnostic.selected.index : "") + "\nModes : " + diagnostic.selected.modes + "\nRéponse : " + diagnostic.selected.response + "\nEH1 p. " + diagnostic.selected.page + " · " + diagnostic.selected.note : "Les commandes TX et réponses RX automatiques apparaissent également dans le journal."; color: "#90aac8"; font.pixelSize: 11; wrapMode: Text.WordWrap }
                    }
                }
            }
            RowLayout {
                TextField { id: indexParam; Layout.preferredWidth: 58; implicitHeight: 40; placeholderText: "Indice"; text: "1"; visible: !!diagnostic.selected.index; Accessible.name: "Indice de commande" }
                TextField { id: valueParam; Layout.fillWidth: true; implicitHeight: 40; placeholderText: "Valeur ou paramètres"; enabled: !!diagnostic.selected.setting; Accessible.name: "Paramètres de commande" }
                ActionButton { text: "Requête ?"; implicitHeight: 40; implicitWidth: 94; enabled: !!diagnostic.selected.query && diagnostic.selected.support !== "unsupported"; onClicked: diagnostic.build(true) }
                ActionButton { text: "Réglage"; implicitHeight: 40; implicitWidth: 84; enabled: !!diagnostic.selected.setting && diagnostic.selected.support !== "unsupported"; onClicked: diagnostic.build(false) }
            }
            RowLayout {
                TextField { id: consoleInput; objectName: "consoleInput"; Layout.fillWidth: true; implicitHeight: 44; placeholderText: "Commande ASCII, ex. SYST:ERR?"; font.family: "Consolas"; selectByMouse: true; enabled: !backend.state.active; onAccepted: backend.sendCommand(text); Accessible.name: "Console de commandes" }
                ActionButton { text: "Envoyer"; enabled: !backend.state.active && backend.state.connected; onClicked: backend.sendCommand(consoleInput.text) }
            }
            RowLayout {
                Text { text: "JOURNAL TX / RX · UTC"; color: "#9eb5ce"; font.pixelSize: 11; font.weight: Font.DemiBold; Layout.fillWidth: true }
                CheckBox { id: hex; text: "Hexadécimal"; implicitHeight: 30 }
            }
            ScrollView {
                id: journalScroll; Layout.fillHeight: true; Layout.fillWidth: true; clip: true
                TextArea {
                    objectName: "journalText"
                    readOnly: true; selectByMouse: true; textFormat: TextEdit.PlainText
                    font.family: "Consolas"; font.pixelSize: 11; color: "#a5c9d6"
                    text: hex.checked ? backend.logHex : backend.logText
                    wrapMode: TextEdit.WrapAnywhere
                    background: Rectangle { color: "#091524"; radius: 7; border.color: "#2b415a" }
                    onTextChanged: cursorPosition = length
                }
            }
        }
    }
}
