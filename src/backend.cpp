#include "backend.h"
#include <QSerialPortInfo>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QJsonDocument>
#include <QCryptographicHash>

Backend::Backend(QString d,bool simulationFlag,QObject *p):QObject(p),directory(d),simulation(simulationFlag),
    preferences(d+"/settings.ini",QSettings::IniFormat),cloud(store) {
    QDir().mkpath(directory); store.open(directory+"/pilotage.sqlite");
    test=std::make_unique<TestController>(engine,store);
    connect(test.get(),&TestController::changed,this,&Backend::changed);
    connect(test.get(),&TestController::message,this,&Backend::tell);
    connect(&engine,&CommandEngine::logChanged,this,&Backend::logChanged);
    connect(&store,&Store::changed,this,[this]{
        searchHistory(historyFilter);
        if(detailMap.contains("testId")) selectTest(detailMap["testId"].toString());
    });
    connect(&cloud,&CloudSync::changed,this,&Backend::cloudChanged);
    engine.setJournalPath(directory+"/serial-"+QDateTime::currentDateTimeUtc().toString("yyyyMMdd-HHmmss")+".log");
    profile=preferences.value("selectedProfile","USB").toString(); loadProfile();
    QFile f(":/data/commands.json"); if(f.open(QIODevice::ReadOnly)) catalogList=QJsonDocument::fromJson(f.readAll()).object()["commands"].toArray().toVariantList();
    test->configure(preferences.value("program/mode","AUTO").toString(),preferences.value("program/number","003").toString(),preferences.value("program/steps","1,2").toString());
    test->setConnection(profile,port,baud,simulation); test->recover();
    if(test->locked()) {
        const auto r=test->recoveryRecord(); profile=r["connectionMode"].toString(); port=r["port"].toString(); baud=r["baud"].toInt(); simulation=r["simulated"].toBool();
    }
    engine.attach(simulation?static_cast<Transport*>(&sim):static_cast<Transport*>(&serial));
    sim.configure(test->mode(),test->programNumber(),test->expectedSteps(),scenario);
    refreshPorts(); searchHistory();
    cloud.configure(QUrl(preferences.value("cloud/url").toString()),preferences.value("cloud/contract").toString(),preferences.value("cloud/enabled",false).toBool());
}
void Backend::tell(QString m) { lastMessage=m; emit messageChanged(); }
QVariantMap Backend::state() const { auto s=test->state();s["databasePath"]=store.path(); return s; }
QVariantMap Backend::settings() const {
    return {{"profile",profile},{"port",port},{"baud",baud},{"scenario",scenario},{"simulation",simulation},
        {"cloudUrl",preferences.value("cloud/url").toString()},{"cloudContract",preferences.value("cloud/contract","pilotage-json-v1").toString()},
        {"cloudEnabled",preferences.value("cloud/enabled",false).toBool()}};
}
void Backend::loadProfile() {
    if(profile!="USB" && profile!="RS-232") profile="USB";
    port=preferences.value(profile+"/port").toString(); baud=profile=="USB"?115200:preferences.value(profile+"/baud",9600).toInt();
}
void Backend::refreshPorts() {
    portList.clear();
    for(const auto &p:QSerialPortInfo::availablePorts()) portList.append(QVariantMap{{"name",p.portName()},{"path",p.systemLocation()},{"description",p.description()+" · "+p.manufacturer()},{"display",p.systemLocation()+" · "+p.description()}});
#ifdef Q_OS_LINUX
    const QDir stable("/dev/serial/by-id");
    for(const auto &name:stable.entryList(QDir::Files|QDir::System)) portList.append(QVariantMap{{"name",name},{"path",stable.absoluteFilePath(name)},{"description",QStringLiteral("Chemin stable")},{"display",stable.absoluteFilePath(name)}});
#endif
    emit portsChanged();
}
bool Backend::chooseProfile(QString m) {
    if(test->locked()) { tell(QStringLiteral("Profil verrouillé tant que l’essai n’est pas réconcilié.")); return false; }
    if(m!="USB" && m!="RS-232") return false;
    disconnectTester(); profile=m; loadProfile(); test->setConnection(profile,port,baud,simulation); emit settingsChanged(); return true;
}
bool Backend::saveSettings(QString p,int b,QString sc) {
    if(test->locked()) { tell(QStringLiteral("Réglages verrouillés pendant l’essai, y compris si son état est inconnu.")); return false; }
    if(!simulation && p.trimmed().isEmpty()) { tell(QStringLiteral("Saisissez un port série.")); return false; }
    if(profile=="USB") b=115200;
    if(!QList<int>{9600,19200,38400,57600,115200}.contains(b)) return false;
    if(!QStringList{"PASS","FAIL","HOLD","INCOMPLETE","STALE","LINK_LOSS"}.contains(sc)) return false;
    if(engine.connected() && (p!=port || b!=baud)) disconnectTester();
    port=p.trimmed();baud=b;scenario=sc;
    preferences.setValue(profile+"/port",port);preferences.setValue(profile+"/baud",baud);preferences.setValue("selectedProfile",profile);preferences.sync();
    test->setConnection(profile,port,baud,simulation);sim.configure(test->mode(),test->programNumber(),test->expectedSteps(),scenario);
    emit settingsChanged();tell(QStringLiteral("Réglages enregistrés pour ")+profile);return preferences.status()==QSettings::NoError;
}
void Backend::connectTester() {
    if(engine.connected()) { if(!test->locked()) identify(); return; }
    engine.reset(); auto &wire=simulation?static_cast<Transport&>(sim):static_cast<Transport&>(serial);
    if(wire.open(port,baud)) identify(); else tell(QStringLiteral("Impossible d’ouvrir le port. Vérifiez le nom, les droits et les autres applications."));
    emit changed();
}
void Backend::disconnectTester() {
    if(test->locked()) { tell(QStringLiteral("Déconnexion volontaire désactivée pendant un essai.")); return; }
    engine.reset();serial.close();sim.close();test->disconnected(QStringLiteral("Testeur déconnecté."));emit changed();
}
QString Backend::validationKey() const {
    const auto s=test->state(); const auto key=s["serial"].toString()+"/"+s["firmware"].toString()+"/"+profile;
    return "validation/"+QString::fromLatin1(QCryptographicHash::hash(key.toUtf8(),QCryptographicHash::Sha256).toHex());
}
void Backend::identify() {
    engine.submit({"*IDN?",true,"identity",1500,[this](bool ok,QByteArray b,QString e){
        if(!ok) { test->disconnected(e); return; }
        test->identified(Gpt::identify(b));
        test->setVoltageValidated(simulation || preferences.value(validationKey(),false).toBool());emit changed();
    }});
}
void Backend::testConnection() {
    if(test->locked()) { tell(QStringLiteral("Identification de diagnostic indisponible pendant l’essai ; utilisez Vérifier l’état.")); return; }
    // Exactly one command: no polling or other query is started by this action.
    if(!engine.connected()) connectTester(); else identify();
}
bool Backend::validateId(QString id) { return test->setObjectId(id); }
void Backend::editId() { test->invalidateObject(); }
bool Backend::configureProgram(QString m,QString p,QString s) {
    if(!test->configure(m,p,s)) return false;
    preferences.setValue("program/mode",m);preferences.setValue("program/number",p);preferences.setValue("program/steps",s);
    if(simulation) sim.configure(test->mode(),test->programNumber(),test->expectedSteps(),scenario);
    return true;
}
void Backend::start() { test->start(); }
void Backend::stop() { test->stop(); }
void Backend::checkState() { test->checkState(); }
void Backend::readResults() { test->readResults(); }
void Backend::continueHold() { test->continueHold(); }
void Backend::observeHold() { test->observeHold(); }
void Backend::simulatePhysicalStop() {
    if(!simulation) return;
    sim.physicalStop();tell(QStringLiteral("STOP physique simulé. Reconnectez si nécessaire puis vérifiez l’état du testeur."));
}
void Backend::searchHistory(QString id) { historyFilter=id;historyList=store.history(id).toVariantList();emit historyChanged(); }
void Backend::selectTest(QString id) { detailMap=store.test(id).toVariantMap();emit detailChanged(); }
bool Backend::exportJson(QUrl dest) {
    const auto id=detailMap.value("testId").toString(); if(id.isEmpty() || !dest.isLocalFile()) { tell(QStringLiteral("Choisissez un essai et un fichier local."));return false; }
    QSaveFile file(dest.toLocalFile());
    if(!file.open(QIODevice::WriteOnly)) {tell(file.errorString());return false;}
    const auto bytes=QJsonDocument(store.test(id)).toJson(QJsonDocument::Indented);
    if(file.write(bytes)!=bytes.size() || !file.commit()) {tell(file.errorString());return false;}
    tell(QStringLiteral("Export JSON enregistré : ")+dest.toLocalFile());return true;
}
void Backend::sendCommand(QString c) {
    c=c.trimmed(); const auto upper=c.toUpper();
    if(test->locked()) {tell(QStringLiteral("Console verrouillée pendant l’essai ; utilisez les commandes de l’écran Test."));return;}
    // All spellings of start/stop are reserved to the tracked test controller.
    if(QRegularExpression("^:?(FUNC|FUNCTION):TEST(?:\\s|$)").match(upper).hasMatch()) {tell(QStringLiteral("Démarrage et arrêt réservés aux boutons de l’essai tracé."));return;}
    if(upper.contains(":GB:") || QRegularExpression("^MANU:EDIT:MODE\\s+GB$").match(upper).hasMatch() || upper.startsWith("SWEEP")) {
        tell(QStringLiteral("Commande d’un autre modèle : non prise en charge par GPT-9803."));return;
    }
    if(!state()["identified"].toBool() && upper!="*IDN?") {tell(QStringLiteral("Identifiez le GPT-9803 avant toute autre commande."));return;}
    if(upper=="*IDN?") {identify();return;}
    const bool query=c.endsWith('?');
    engine.submit({c,query,"console",2000,[this,query](bool ok,QByteArray b,QString e){
        tell(ok?(b.isEmpty()?QStringLiteral("Commande transmise ; vérifier le résultat et SYST:ERR?."):QString::fromLatin1(b)):e);
        if(!query) test->identified(Gpt::Identity{state()["model"].toString(),state()["serial"].toString(),state()["firmware"].toString(),true});
        emit changed();
    }});
}
bool Backend::setVoltageValidation(bool v) {
    if(test->locked() || !state()["identified"].toBool()) return false;
    preferences.setValue(validationKey(),v);preferences.sync();test->setVoltageValidated(v||simulation);emit changed();return true;
}
bool Backend::configureCloud(QString url,QString contract,bool on) {
    if(!cloud.configure(QUrl(url),contract,on)) return false;
    preferences.setValue("cloud/url",url);preferences.setValue("cloud/contract",contract);preferences.setValue("cloud/enabled",on);preferences.sync();emit settingsChanged();return true;
}
