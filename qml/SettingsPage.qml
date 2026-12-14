import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ScrollView {
    id: scroll
    clip: true; contentWidth: availableWidth
    ColumnLayout {
        width: scroll.availableWidth; spacing: 14
        Card {
            Layout.fillWidth: true; implicitHeight: serialSection.implicitHeight + 30
            ColumnLayout {
                id: serialSection; anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 15; spacing: 10
                RowLayout {
                    Text { text: "TESTEUR · LIAISON SÉRIE"; color: "#a7bed9"; font.pixelSize: 12; font.weight: Font.DemiBold; Layout.fillWidth: true }
                    Text { text: "8N1 · aucun contrôle de flux"; color: "#839fbc"; font.pixelSize: 11 }
                }
                RowLayout {
                    ComboBox { id: profile; objectName: "profileCombo"; Layout.preferredWidth: 154; implicitHeight: 44; model: ["USB", "RS-232"]; currentIndex: backend.settings.profile === "USB" ? 0 : 1; enabled: !backend.state.active; onActivated: backend.chooseProfile(currentText) }
                    TextField { id: port; objectName: "portInput"; Layout.fillWidth: true; implicitHeight: 44; text: backend.settings.port; enabled: !backend.state.active; placeholderText: "COM6 ou /dev/ttyACM0"; selectByMouse: true; Accessible.name: "Port série" }
                    ComboBox { id: baud; Layout.preferredWidth: 124; implicitHeight: 44; model: [9600,19200,38400,57600,115200]; currentIndex: model.indexOf(backend.settings.baud); enabled: !backend.state.active && backend.settings.profile === "RS-232" }
                }
                RowLayout {
                    ComboBox { Layout.fillWidth: true; implicitHeight: 44; model: backend.ports; textRole: "display"; enabled: !backend.state.active; displayText: currentIndex < 0 ? "Ports disponibles" : currentText; onActivated: port.text = backend.ports[currentIndex].path }
                    ActionButton { text: "Actualiser"; onClicked: backend.refreshPorts() }
                    ActionButton { text: "Enregistrer les réglages"; enabled: !backend.state.active; onClicked: backend.saveSettings(port.text,Number(baud.currentText),scenario.currentText) }
                }
                Text { Layout.fillWidth: true; text: "Sélectionnez aussi USB ou RS232 sur le testeur : UTILITY → INTER. Un adaptateur USB–RS-232 côté PC reste en mode RS-232. Les chemins /dev/serial/by-id/ sont acceptés."; color: "#8fa8c4"; font.pixelSize: 12; wrapMode: Text.WordWrap }
                RowLayout {
                    ActionButton { objectName: "connectButton"; text: backend.state.active ? "Reconnecter le même port" : "Connecter"; enabled: !backend.state.connected; onClicked: { if (backend.state.active || backend.saveSettings(port.text,Number(baud.currentText),scenario.currentText)) backend.connectTester() } }
                    ActionButton { text: "Déconnecter"; enabled: backend.state.connected && !backend.state.active; onClicked: backend.disconnectTester() }
                    ActionButton { text: "Tester la connexion"; enabled: !backend.state.active; onClicked: { if (backend.saveSettings(port.text,Number(baud.currentText),scenario.currentText)) backend.testConnection() } }
                    Item { Layout.fillWidth: true }
                }
                Text { Layout.fillWidth: true; text: backend.state.identified ? backend.state.model + "  ·  N° " + backend.state.serial + "  ·  Firmware " + backend.state.firmware : "Le test de connexion transmet uniquement *IDN?. Vérifiez ensuite l’état depuis l’écran Test."; color: "#68d7ba"; font.pixelSize: 12; wrapMode: Text.WordWrap }
            }
        }
        Card {
            Layout.fillWidth: true; implicitHeight: programSection.implicitHeight + 30
            ColumnLayout {
                id: programSection; anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 15; spacing: 9
                Text { text: "PROGRAMME ATTENDU"; color: "#a7bed9"; font.pixelSize: 12; font.weight: Font.DemiBold }
                RowLayout {
                    ComboBox { id: mode; implicitHeight: 44; model: ["MANU","AUTO"]; currentIndex: backend.state.mode === "AUTO" ? 1 : 0; enabled: !backend.state.active }
                    TextField { id: program; Layout.preferredWidth: 150; implicitHeight: 44; text: backend.state.program; placeholderText: "Programme : 003"; enabled: !backend.state.active; Accessible.name: "Numéro de programme" }
                    TextField { id: steps; Layout.fillWidth: true; implicitHeight: 44; text: backend.state.expectedSteps; placeholderText: "Étapes : 1,2"; enabled: !backend.state.active && mode.currentText === "AUTO"; Accessible.name: "Étapes attendues" }
                    ActionButton { text: "Appliquer"; enabled: !backend.state.active; onClicked: backend.configureProgram(mode.currentText,program.text,steps.text) }
                }
                Text { Layout.fillWidth: true; text: "Le programme est sélectionné sur le testeur. L’application vérifie son mode et son numéro avant le démarrage. Numéro AUTO et numéros d’étapes sont distincts."; color: "#8fa8c4"; font.pixelSize: 12; wrapMode: Text.WordWrap }
                RowLayout {
                    visible: backend.settings.simulation
                    Text { text: "Scénario du simulateur"; color: "#e0bc7d"; font.pixelSize: 12 }
                    ComboBox { id: scenario; implicitHeight: 44; Layout.fillWidth: true; model: ["PASS","FAIL","HOLD","INCOMPLETE","STALE","LINK_LOSS"]; enabled: !backend.state.active; currentIndex: model.indexOf(backend.settings.scenario); onActivated: backend.saveSettings(port.text,Number(baud.currentText),currentText) }
                }
            }
        }
        Card {
            Layout.fillWidth: true; implicitHeight: qualification.implicitHeight + 30
            ColumnLayout {
                id: qualification; anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 15; spacing: 8
                Text { text: "QUALIFICATION DES MESURES"; color: "#a7bed9"; font.pixelSize: 12; font.weight: Font.DemiBold }
                CheckBox { text: "Tension en cours d’essai vérifiée comme mesurée sur ce banc"; checked: backend.state.voltageValidated; enabled: !backend.state.active && backend.state.identified && !backend.state.simulated; onClicked: backend.setVoltageValidation(checked) }
                Text { Layout.fillWidth: true; text: "À cocher après la procédure de validation sur banc. Ce réglage est lié au numéro de série, au firmware et à l’interface. Sans validation, voltageV reste null ; la réponse brute et la valeur rapportée sont conservées."; color: "#8fa8c4"; font.pixelSize: 12; wrapMode: Text.WordWrap }
                Text { Layout.fillWidth: true; text: "Base locale : " + backend.state.databasePath; color: "#7593b3"; font.pixelSize: 11; wrapMode: Text.WrapAnywhere }
            }
        }
        Card {
            Layout.fillWidth: true; implicitHeight: cloudSection.implicitHeight + 30
            ColumnLayout {
                id: cloudSection; anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 15; spacing: 9
                Text { text: "SYNCHRONISATION HTTPS"; color: "#a7bed9"; font.pixelSize: 12; font.weight: Font.DemiBold }
                TextField { id: url; Layout.fillWidth: true; implicitHeight: 44; text: backend.settings.cloudUrl; placeholderText: "https://votre-serveur/api/tests"; selectByMouse: true; Accessible.name: "URL HTTPS" }
                RowLayout {
                    TextField { id: contract; Layout.fillWidth: true; implicitHeight: 44; text: backend.settings.cloudContract; Accessible.name: "Contrat API" }
                    CheckBox { id: enabled; text: "Activer"; checked: backend.settings.cloudEnabled }
                    ActionButton { text: "Enregistrer"; onClicked: backend.configureCloud(url.text,contract.text,enabled.checked) }
                }
                Text { Layout.fillWidth: true; text: backend.cloudStatus; color: "#8fa8c4"; font.pixelSize: 12; wrapMode: Text.WordWrap }
            }
        }
    }
}
