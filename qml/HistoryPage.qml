import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "Format.js" as Format

Item {
    FileDialog { id: exportDialog; title: "Exporter l’essai"; fileMode: FileDialog.SaveFile; nameFilters: ["Fichier JSON (*.json)"]; defaultSuffix: "json"; onAccepted: backend.exportJson(selectedFile) }
    RowLayout {
        anchors.fill: parent; spacing: 14
        ColumnLayout {
            Layout.preferredWidth: 264; Layout.maximumWidth: 264; Layout.fillHeight: true; spacing: 10
            TextField { objectName: "historySearch"; Layout.fillWidth: true; Layout.preferredHeight: 44; placeholderText: "Rechercher un ID d’objet"; selectByMouse: true; onTextChanged: backend.searchHistory(text); Accessible.name: "Recherche par identifiant" }
            Text { text: backend.history.length + " essais · 500 derniers affichés"; color: "#809ab8"; font.pixelSize: 11 }
            ListView {
                id: list; Layout.fillHeight: true; Layout.fillWidth: true; clip: true; spacing: 7; model: backend.history
                ScrollBar.vertical: ScrollBar { }
                delegate: ItemDelegate {
                    required property var modelData
                    width: ListView.view.width; height: 77
                    onClicked: backend.selectTest(modelData.testId)
                    contentItem: ColumnLayout {
                        spacing: 3
                        RowLayout {
                            Text { text: modelData.objectId; color: "#e5effc"; font.pixelSize: 16; font.weight: Font.DemiBold; Layout.fillWidth: true; elide: Text.ElideRight }
                            Text { text: Format.verdict(modelData.verdict); color: modelData.verdict === "PASS" ? "#66dfbe" : modelData.verdict === "FAIL" ? "#fa8994" : "#cfb783"; font.pixelSize: 10 }
                        }
                        Text { text: modelData.startedAt.replace("T"," ").substring(0,19) + " UTC"; font.pixelSize: 11; color: "#93aaca" }
                        Text { text: Format.status(modelData.status); font.pixelSize: 10; color: "#7d95b3" }
                    }
                    background: Rectangle { radius: 8; color: backend.detail.testId === modelData.testId ? "#244156" : "#16263b"; border.color: parent.activeFocus ? "#64dfbb" : "#2c3d53" }
                }
                Text { anchors.centerIn: parent; text: "Aucun essai enregistré"; visible: list.count === 0; color: "#839ab7"; font.pixelSize: 13 }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 10
            RowLayout {
                ColumnLayout {
                    Layout.fillWidth: true; spacing: 3
                    Text { text: backend.detail.objectId || "Sélectionnez un essai"; font.pixelSize: 22; font.weight: Font.DemiBold; color: "#edf4ff"; Layout.fillWidth: true; elide: Text.ElideRight }
                    Text { text: backend.detail.testId || "Les essais interrompus restent consultables."; color: "#91a8c3"; font.pixelSize: 10; Layout.fillWidth: true; elide: Text.ElideRight }
                }
                ActionButton { text: "Exporter JSON"; enabled: !!backend.detail.testId; onClicked: exportDialog.open() }
            }
            Text { Layout.fillWidth: true; text: backend.detail.testId ? backend.detail.mode + " " + backend.detail.program + "  ·  " + Format.status(backend.detail.status) + "  ·  " + Format.verdict(backend.detail.verdict) + (backend.detail.simulated ? "  ·  SIMULATION" : "") : ""; color: "#a9c1dc"; font.pixelSize: 12; wrapMode: Text.Wrap }
            VoltageChart { Layout.fillWidth: true; Layout.preferredHeight: 166; samples: backend.detail.samples || [] }
            Text { text: "RÉSULTATS PAR ÉTAPE"; color: "#96adc8"; font.pixelSize: 11; font.weight: Font.DemiBold }
            ListView {
                Layout.fillHeight: true; Layout.fillWidth: true; clip: true; spacing: 6; model: backend.detail.steps || []
                ScrollBar.vertical: ScrollBar { }
                delegate: Column {
                    required property var modelData
                    width: ListView.view.width; spacing: 3
                    Text { text: "Étape " + modelData.step + " · " + modelData.function + " · " + Format.verdict(modelData.verdict); color: "#d8e5f6"; font.pixelSize: 13 }
                    Text { text: modelData.raw; color: "#89a3c0"; font.family: "Consolas"; font.pixelSize: 11; width: parent.width; wrapMode: Text.WrapAnywhere }
                    Text { text: modelData.provenance; color: "#7f99b9"; font.pixelSize: 10; width: parent.width; wrapMode: Text.WordWrap }
                }
            }
        }
    }
}
