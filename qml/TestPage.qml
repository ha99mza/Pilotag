import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Format.js" as Format

Item {
    ColumnLayout {
        anchors.fill: parent; spacing: 12
        RowLayout {
            Layout.fillWidth: true; spacing: 12
            Card {
                Layout.fillWidth: true; Layout.preferredHeight: 114
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 7
                    RowLayout {
                        Text { text: "IDENTIFICATION DE L’OBJET"; color: "#9ab0ca"; font.pixelSize: 11; font.weight: Font.DemiBold; Layout.fillWidth: true }
                        Text { text: backend.state.objectValid ? "✓ Validé" : "Entrée pour valider"; color: backend.state.objectValid ? "#64ddbc" : "#8298b5"; font.pixelSize: 11 }
                    }
                    RowLayout {
                        TextField {
                            id: objectInput; objectName: "objectInput"
                            Layout.fillWidth: true; Layout.preferredHeight: 46
                            placeholderText: "Scanner ou saisir l’ID"; font.pixelSize: 19; selectByMouse: true; maximumLength: 128
                            enabled: !backend.state.active
                            Component.onCompleted: text = backend.state.objectId
                            Connections {
                                target: backend
                                function onChanged() { if (backend.state.active) objectInput.text = backend.state.objectId }
                            }
                            onTextEdited: backend.editId()
                            onAccepted: backend.validateId(text)
                            Accessible.name: "Identifiant de l’objet"
                        }
                        ActionButton { text: "Valider"; implicitWidth: 90; enabled: !backend.state.active; onClicked: backend.validateId(objectInput.text) }
                    }
                    Text { text: "Les zéros initiaux sont conservés. Le scan ne démarre aucun essai."; color: "#8198b5"; font.pixelSize: 11 }
                }
            }
            Card {
                Layout.preferredWidth: 235; Layout.preferredHeight: 114
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 4
                    Text { text: "PROGRAMME ATTENDU"; color: "#9ab0ca"; font.pixelSize: 11; font.weight: Font.DemiBold }
                    Text { text: backend.state.mode + "  " + backend.state.program; color: "#edf5ff"; font.pixelSize: 26; font.weight: Font.DemiBold }
                    Text { text: "Étapes : " + backend.state.expectedSteps; color: "#a5bad3"; font.pixelSize: 12 }
                    Text { text: "À sélectionner sur le testeur"; color: "#8298b5"; font.pixelSize: 11 }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true; spacing: 10
            Metric { Layout.fillWidth: true; caption: "TEMPS ÉCOULÉ"; value: backend.state.elapsed; hint: "Depuis l’enregistrement du début" }
            Metric { Layout.preferredWidth: 118; caption: "ÉTAPE"; value: backend.state.step; hint: backend.state.mode }
            Metric { Layout.fillWidth: true; caption: "DERNIÈRE TENSION MESURÉE"; value: backend.state.voltage; valueColor: "#63dfbd"; hint: backend.state.simulated ? "Valeur simulée" : "— si non qualifiée sur le banc" }
        }
        Card {
            Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 72
            RowLayout {
                anchors.fill: parent; anchors.margins: 14; spacing: 20
                ColumnLayout {
                    Layout.preferredWidth: 138
                    Text { text: "VERDICT"; color: "#95abc6"; font.pixelSize: 11 }
                    Text { text: Format.verdict(backend.state.verdict); color: backend.state.verdict === "PASS" ? "#64dfbb" : backend.state.verdict === "FAIL" ? "#ff8894" : "#e0c38e"; font.pixelSize: text.length > 8 ? 19 : 26; font.weight: Font.Bold }
                }
                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true; spacing: 3
                    model: backend.state.steps
                    ScrollBar.vertical: ScrollBar { }
                    delegate: Text {
                        required property var modelData
                        width: ListView.view.width; font.pixelSize: 12; color: "#bed0e7"; elide: Text.ElideRight
                        text: "Étape " + modelData.step + "  ·  " + modelData.function + "  ·  " + Format.verdict(modelData.verdict) + "  ·  " + (modelData.reportedVoltageV === null ? "—" : modelData.reportedVoltageV + " V finaux")
                    }
                    Text { anchors.centerIn: parent; visible: parent.count === 0; text: backend.state.physical + "  ·  " + (backend.state.port || "Aucun port sélectionné"); color: "#829bb9"; font.pixelSize: 12 }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            ActionButton { objectName: "checkStateButton"; text: "Vérifier l’état"; enabled: backend.state.identified; onClicked: backend.checkState() }
            ActionButton { text: "Lire le résultat"; enabled: backend.state.active; onClicked: backend.readResults() }
            ActionButton { text: "HOLD en façade"; visible: backend.state.active && backend.state.mode === "AUTO" && !backend.state.hold; onClicked: backend.observeHold(); ToolTip.visible: hovered; ToolTip.text: "Confirmer uniquement si HOLD est affiché sur le testeur." }
            ActionButton { text: "Continuer"; visible: backend.state.hold; onClicked: backend.continueHold() }
            Item { Layout.fillWidth: true }
            ActionButton { objectName: "startButton"; text: "▶  Démarrer"; tone: "primary"; implicitWidth: 154; enabled: backend.state.canStart; onClicked: backend.start() }
        }
    }
}
