#include "testcontroller.h"
#include <QUuid>
#include <QRegularExpression>
#include <QJsonDocument>
#include <QDateTime>

TestController::TestController(CommandEngine &e,Store &s,QObject *p):QObject(p),engine(e),store(s) {
    pollTimer.setInterval(400); sampleTimer.setInterval(1000); sampleTimer.setTimerType(Qt::PreciseTimer); displayTimer.setInterval(200);
    connect(&pollTimer,&QTimer::timeout,this,[this]{ if(active && phase=="executing" && engine.idle() && identityReady) checkState(); });
    connect(&sampleTimer,&QTimer::timeout,this,&TestController::sample);
    connect(&displayTimer,&QTimer::timeout,this,&TestController::changed);
    connect(&engine,&CommandEngine::linkFault,this,&TestController::disconnected);
    storageOk=store.writable();
    if(!storageOk) storageText=QStringLiteral("Base non accessible en écriture : ")+store.error();
}
void TestController::notify(QString text) { notice=text; emit message(text); emit changed(); }
bool TestController::canStart() const { return !active && identityReady && physical==Gpt::RunState::Off && objectValid && storageOk && engine.idle(); }
QVariantMap TestController::state() const {
    QString label=QStringLiteral("Prêt pour un essai");
    if(status=="STARTING") label=QStringLiteral("Préparation de l’essai");
    else if(status=="RUNNING") label=QStringLiteral("Essai en cours");
    else if(status=="HOLD") label=QStringLiteral("HOLD · attente opérateur");
    else if(status=="STOP_REQUESTED") label=QStringLiteral("Arrêt demandé");
    else if(status=="UNKNOWN" || (active && physical==Gpt::RunState::Unknown)) label=QStringLiteral("État du testeur inconnu");
    else if(status=="COMPLETED") label=QStringLiteral("Essai terminé");
    else if(status=="INTERRUPTED") label=QStringLiteral("Essai interrompu");
    else if(status=="INCOMPLETE") label=QStringLiteral("Résultats incomplets");
    if(!identityReady && !active) label=QStringLiteral("Testeur à identifier");
    const auto seconds=active && elapsed.isValid()?elapsed.elapsed()/1000:elapsedFinal/1000;
    return {{"active",active},{"canStart",canStart()},{"objectId",objectId},{"objectValid",objectValid},{"testId",testId},
        {"mode",testMode},{"program",program},{"expectedSteps",[this]{QStringList a;for(int s:expected)a<<QString::number(s);return a.join(", ");}()},
        {"status",status},{"statusLabel",label},{"verdict",verdict},{"physical",Gpt::stateName(physical)},
        {"elapsed",QString("%1:%2").arg(seconds/60,2,10,QChar('0')).arg(seconds%60,2,10,QChar('0'))},
        {"step",currentStep>0?QString::number(currentStep):QStringLiteral("—")},{"voltage",voltageText},
        {"steps",stepResults.toVariantList()},{"notice",notice},{"storage",storageText},{"storageOk",storageOk},
        {"identified",identityReady},{"model",identity.model},{"serial",identity.serial},{"firmware",identity.firmware},
        {"connection",linkMode},{"port",port},{"baud",baud},{"simulated",simulated},{"hold",status=="HOLD"},
        {"connected",engine.connected()},{"voltageValidated",voltageValidated}};
}
bool TestController::setObjectId(const QString &value) {
    if(active) return false;
    objectId=value; objectValid=Gpt::validObjectId(value);
    notify(objectValid?QStringLiteral("ID validé. Utilisez Démarrer pour lancer l’essai."):QStringLiteral("ID requis : 1 à 128 caractères imprimables, sans espace.")); return objectValid;
}
void TestController::invalidateObject() { if(!active) { objectValid=false; emit changed(); } }
bool TestController::configure(QString m,QString p,QString steps) {
    if(active) return false;
    bool ok=false; const int n=p.toInt(&ok);
    if((m!="MANU" && m!="AUTO") || !ok || n<(m=="AUTO"?1:0) || n>100 || !QRegularExpression("^\\d{1,3}$").match(p).hasMatch()) { notify(QStringLiteral("Programme attendu : MANU 000–100 ou AUTO 001–100.")); return false; }
    QList<int> parsed;
    if(m=="MANU") parsed={1};
    else for(const auto &part:steps.split(',')) {
        const int s=part.trimmed().toInt(&ok);
        if(!ok || s<1 || s>16 || parsed.contains(s)) { notify(QStringLiteral("Étapes AUTO : nombres distincts de 1 à 16, séparés par des virgules.")); return false; }
        parsed.append(s);
    }
    std::sort(parsed.begin(),parsed.end()); testMode=m; program=p.rightJustified(3,'0'); expected=parsed; emit changed(); return true;
}
void TestController::setConnection(QString m,QString p,int b,bool sim) { if(active) return; linkMode=m;port=p;baud=b;simulated=sim;emit changed(); }
void TestController::identified(const Gpt::Identity &id) {
    identity=id; identityReady=id.valid;
    if(active && (id.serial!=expectedIdentity.serial || id.model!=expectedIdentity.model || id.firmware!=expectedIdentity.firmware)) {
        identityReady=false; unknown(QStringLiteral("Identité différente de l’appareil de l’essai. Reconnectez le même testeur et firmware.")); return;
    }
    physical=Gpt::RunState::Unknown;
    notify(identityReady?QStringLiteral("Testeur identifié. Vérifiez son état avant de démarrer."):QStringLiteral("Modèle inattendu ou identification incomplète : GPT-9803 requis."));
}
void TestController::disconnected(const QString &reason) {
    identityReady=false; physical=Gpt::RunState::Unknown;
    if(active) unknown(reason); else notify(reason);
}
void TestController::unknown(QString reason) {
    physical=Gpt::RunState::Unknown;
    if(active) {
        interrupted=true; status=stopRequested?"STOP_REQUESTED":"UNKNOWN"; phase="executing";
        store.updateTest(testId,"UNKNOWN","INCOMPLETE",{},true);
    }
    notify(reason+QStringLiteral(" État du testeur inconnu. Utilisez le bouton STOP physique, puis reconnectez le même port et vérifiez l’état."));
}
void TestController::query(QString c,Reply cb) { engine.submit({c,true,"controller",1500,std::move(cb)}); }
void TestController::start() {
    if(!canStart()) { notify(QStringLiteral("Démarrage indisponible : validez l’ID, la connexion, l’état et la base.")); return; }
    if(!store.writable()) { failStorage(); return; }
    testId=QUuid::createUuid().toString(QUuid::WithoutBraces); startedAt=Gpt::utcNow(); finishedAt.clear();
    QJsonArray steps; for(int s:expected) steps.append(s);
    QJsonObject t{{"testId",testId},{"objectId",objectId},{"startedAt",startedAt},{"model",identity.model},{"serial",identity.serial},{"firmware",identity.firmware},
        {"connectionMode",linkMode},{"port",port},{"baud",baud},{"mode",testMode},{"program",program},{"expectedSteps",steps},{"simulated",simulated},{"voltageValidated",voltageValidated}};
    // Persist intent, then reserve identity and the engine, before any start bytes.
    if(!store.beginTest(t)) { failStorage(); return; }
    active=true; engine.setExclusive(true); expectedIdentity=identity;
    sawOn=false; stopRequested=false; interrupted=false; mayHaveStarted=false; currentStep=0;
    before.clear(); witnessed.clear(); confirmed.clear(); stepResults={}; status="STARTING"; verdict="PENDING"; phase="preparing";
    storageText=QStringLiteral("Début enregistré localement"); voltageText=QStringLiteral("—"); elapsed.start(); displayTimer.start();
    emit changed();
    query("FUNC:TEST?",[this](bool ok,QByteArray b,QString e){
        if(!active || stopRequested) return;
        if(!ok || Gpt::runState(b)!=Gpt::RunState::Off) { unknown(e.isEmpty()?QStringLiteral("Le testeur n’est pas disponible."):e); return; }
        physical=Gpt::RunState::Off; prepareProgram();
    });
}
void TestController::prepareProgram() {
    query("MAIN:FUNC?",[this](bool ok,QByteArray b,QString e){
        if(stopRequested) return;
        if(!ok) { unknown(e); return; }
        if(QString::fromLatin1(b).trimmed()!=testMode+" MODE") { interrupted=true; notify(QStringLiteral("Le mode sélectionné sur le testeur diffère du mode attendu.")); finalize(); return; }
        query(testMode+":STEP?",[this](bool success,QByteArray reply,QString error){
            if(stopRequested) return;
            bool numeric=false; const int n=reply.trimmed().toInt(&numeric);
            if(!success) { unknown(error); return; }
            if(!numeric || n!=program.toInt()) { interrupted=true; notify(QStringLiteral("Le programme sélectionné sur le testeur diffère du programme attendu.")); finalize(); return; }
            baseline(0);
        });
    });
}
QString TestController::measCommand(int step) const { return testMode=="MANU"?"MEAS?":QString("MEAS%1?").arg(step); }
void TestController::baseline(int i) {
    if(stopRequested) return;
    if(i>=expected.size()) { sendStart(); return; }
    query(measCommand(expected[i]),[this,i](bool ok,QByteArray b,QString e){
        if(stopRequested) return;
        if(!ok) { unknown(e); return; }
        before[expected[i]]=b; baseline(i+1);
    });
}
void TestController::sendStart() {
    if(stopRequested) return;
    mayHaveStarted=true; phase="executing";
    engine.submit({"FUNC:TEST ON",false,"controller",1500,[this](bool ok,QByteArray,QString e){
        if(!active) return;
        pollTimer.start(); sampleTimer.start();
        if(!ok) unknown(e); // Never resubmit ON; only query the physical state.
        else { status=stopRequested?"STOP_REQUESTED":"RUNNING"; store.updateTest(testId,status,"PENDING",{},true); emit changed(); }
        if(engine.connected()) checkState();
    }});
}
void TestController::checkState() {
    if(!identityReady || !engine.connected()) { notify(QStringLiteral("Identifiez d’abord le testeur. En cas d’incertitude, utilisez STOP physique.")); return; }
    query("FUNC:TEST?",[this](bool ok,QByteArray b,QString e){
        if(!ok) { if(active) unknown(e); else notify(e); return; }
        physical=Gpt::runState(b);
        if(physical==Gpt::RunState::Unknown) { unknown(QStringLiteral("Réponse d’état non reconnue : ")+QString::fromLatin1(b)); return; }
        if(!active) { notify(physical==Gpt::RunState::Off?QStringLiteral("Testeur disponible."):QStringLiteral("Testeur occupé : un essai externe est en cours.")); return; }
        if(physical==Gpt::RunState::On || physical==Gpt::RunState::Hold) {
            sawOn=true;
            if(!stopRequested) status=physical==Gpt::RunState::Hold?"HOLD":"RUNNING";
            if(testMode=="MANU") currentStep=1;
            if(testMode=="AUTO" && physical==Gpt::RunState::On) pollStep();
        } else if(phase=="executing" && (sawOn || interrupted || stopRequested || elapsed.elapsed()>1800)) {
            readResults();
        }
        emit changed();
    });
}
void TestController::pollStep() {
    query("*SRE?",[this](bool ok,QByteArray b,QString e){
        if(!ok) { unknown(e); return; }
        bool valid=false; const int s=b.trimmed().toInt(&valid);
        if(valid && s>=1 && s<=16) {
            const int previous=currentStep;
            currentStep=s;
            if(mayHaveStarted && !interrupted && expected.contains(s)) witnessed.insert(s);
            if(previous>0 && previous!=s && witnessed.contains(previous) && !interrupted) {
                query(measCommand(previous),[this,previous](bool success,QByteArray data,QString){
                    if(!success || !active || interrupted) return;
                    auto r=stepResult(previous,Gpt::measurement(data));
                    if(r["confirmedCurrentRun"].toBool()) {
                        confirmed[previous]=r;
                        if(!store.addStep(testId,r)) failStorage();
                    }
                });
            }
        } else currentStep=0;
        emit changed();
    });
}
void TestController::sample() {
    if(!active || !elapsed.isValid()) return;
    const QString id=testId;
    QJsonObject point{{"timestamp",Gpt::utcNow()},{"elapsedMs",elapsed.elapsed()},
        {"step",currentStep>0?QJsonValue(currentStep):QJsonValue(QJsonValue::Null)},
        {"voltageV",QJsonValue(QJsonValue::Null)},{"currentA",QJsonValue(QJsonValue::Null)},
        {"resistanceOhm",QJsonValue(QJsonValue::Null)},{"quality","unavailable"},{"reason","Requête indisponible, liaison occupée ou état inconnu."}};
    if(!store.addSample(id,point)) { failStorage(); return; }
    if(!identityReady || !engine.idle() || physical!=Gpt::RunState::On || (testMode=="AUTO" && currentStep==0)) return;
    const int step=testMode=="MANU"?1:currentStep;
    query(measCommand(step),[this,id,point,step](bool ok,QByteArray b,QString) mutable {
        if(!ok) return;
        const auto m=Gpt::measurement(b); point["raw"]=m.raw; point["receivedAt"]=Gpt::utcNow();
        point["reportedVoltageV"]=Gpt::number(m.reportedVoltageV);
        const bool live=m.valid && (m.judgment=="TEST" || m.judgment=="RAMP");
        if(live && !interrupted && mayHaveStarted) witnessed.insert(step);
        if(live) { point["currentA"]=Gpt::number(m.currentA); point["resistanceOhm"]=Gpt::number(m.resistanceOhm); }
        if(live && voltageValidated) {
            point["voltageV"]=Gpt::number(m.reportedVoltageV); point["quality"]=simulated?"simulated":"measured"; point["reason"]="";
            voltageText=QString::number(m.reportedVoltageV.value_or(0),'f',0)+" V";
        } else {
            point["quality"]=live?"unverified_voltage":"not_live";
            point["reason"]=live?"Nature de la tension non qualifiée sur ce numéro de série / firmware.":"Réponse finale, VIEW, HOLD ou invalide ; aucune mesure instantanée attribuée.";
        }
        if(!store.amendSample(id,point)) failStorage();
        if(m.judgment=="HOLD" && active && !stopRequested) { status="HOLD"; physical=Gpt::RunState::Hold; }
        emit changed();
    });
}
void TestController::stop() {
    if(!active) return;
    stopRequested=true; interrupted=true; status="STOP_REQUESTED"; phase="executing";
    store.updateTest(testId,status,"INCOMPLETE",{},true); emit changed();
    engine.cancelQueued();
    if(!engine.connected() || !identityReady) { unknown(QStringLiteral("Arrêt non transmis.")); return; }
    engine.submit({"FUNC:TEST OFF",false,"controller",1000,[this](bool ok,QByteArray,QString e){
        if(!ok) unknown(e);
        if(engine.connected() && identityReady) checkState();
    }},true);
    pollTimer.start();
}
void TestController::readResults() {
    if(!active) { notify(QStringLiteral("Aucun essai actif à rattacher. Consultez l’historique ou la console.")); return; }
    if(phase=="preparing") { notify(QStringLiteral("Préparation en cours : attendez ou demandez l’arrêt.")); return; }
    if(physical!=Gpt::RunState::Off) { checkState(); return; }
    if(phase=="collecting") return;
    phase="collecting"; sampleTimer.stop(); pollTimer.stop(); stepResults={}; collect(0);
}
void TestController::collect(int i) {
    if(i>=expected.size()) { finalize(); return; }
    const int s=expected[i];
    query(measCommand(s),[this,i,s](bool ok,QByteArray b,QString e){
        if(!active || phase!="collecting") return;
        if(!ok) { unknown(e); return; }
        const auto m=Gpt::measurement(b);
        auto result=confirmed.contains(s)?confirmed.value(s):stepResult(s,m);
        if(result["confirmedCurrentRun"].toBool()) confirmed[s]=result;
        stepResults.append(result); if(!store.addStep(testId,result)) { failStorage(); return; }
        emit changed(); collect(i+1);
    });
}
QJsonObject TestController::stepResult(int s,const Gpt::Measurement &m) const {
    const bool terminal=m.valid && (m.judgment=="PASS" || m.judgment=="FAIL");
    // This protocol has no execution identifier. Conservatively require both a
    // witnessed step and a result different from the pre-start snapshot.
    // Identical legitimate results remain INCOMPLETE instead of guessing freshness.
    const auto initial=Gpt::measurement(before.value(s));
    const bool fresh=terminal && sawOn && mayHaveStarted && witnessed.contains(s) && !interrupted
        && initial.valid && !Gpt::sameMeasurement(m,initial);
    auto r=m.json();r["step"]=s;r["confirmedCurrentRun"]=fresh;r["verdict"]=fresh?m.judgment:"INCOMPLETE";
    r["voltageKind"]="final_reported";r["baselineRaw"]=QString::fromLatin1(before.value(s));
    r["provenance"]=fresh?"Étape active observée, résultat terminal différent de la référence avant démarrage, liaison continue."
        :"Appartenance non confirmée : arrêt, étape non observée ou résultat identique à la référence précédente.";
    return r;
}
void TestController::finalize() {
    bool all=stepResults.size()==expected.size(),fail=false;
    for(const auto &v:stepResults) { const auto s=v.toObject(); all=all && s["verdict"]=="PASS"; fail=fail || s["verdict"]=="FAIL"; }
    verdict=fail?"FAIL":all?"PASS":"INCOMPLETE";
    status=interrupted?"INTERRUPTED":(all||fail)?"COMPLETED":"INCOMPLETE";
    if(interrupted && !fail) verdict="INCOMPLETE";
    finishedAt=Gpt::utcNow();
    if(!store.updateTest(testId,status,verdict,finishedAt,false)) { failStorage(); return; }
    elapsedFinal=elapsed.isValid()?elapsed.elapsed():0;
    active=false; objectValid=false; engine.setExclusive(false); phase.clear();
    sampleTimer.stop();pollTimer.stop();displayTimer.stop();
    storageText=QStringLiteral("Essai enregistré localement"); recovered={}; emit changed();
}
void TestController::failStorage() {
    storageOk=false; storageText=QStringLiteral("Erreur d’enregistrement : ")+store.error();
    notify(storageText);
    if(active && !stopRequested) stop();
}
void TestController::continueHold() {
    if(!active || status!="HOLD" || !identityReady || stopRequested) return;
    status="RUNNING"; physical=Gpt::RunState::Unknown; emit changed();
    engine.submit({"FUNC:TEST ON",false,"controller",1500,[this](bool ok,QByteArray,QString e){ if(!ok) unknown(e); if(engine.connected()) checkState(); }});
}
void TestController::observeHold() {
    if(active && testMode=="AUTO" && !stopRequested && identityReady && phase=="executing") {
        physical=Gpt::RunState::Hold; status="HOLD";
        notify(QStringLiteral("HOLD confirmé par l’opérateur sur la façade. Continuer avance explicitement le programme."));
    }
}
void TestController::recover() {
    recovered=store.recover(); if(recovered.isEmpty()) return;
    testId=recovered["testId"].toString();objectId=recovered["objectId"].toString();startedAt=recovered["startedAt"].toString();
    testMode=recovered["mode"].toString();program=recovered["program"].toString();linkMode=recovered["connectionMode"].toString();
    port=recovered["port"].toString();baud=recovered["baud"].toInt();simulated=recovered["simulated"].toBool();
    expected.clear();for(const auto &s:recovered["expectedSteps"].toArray()) expected.append(s.toInt());
    confirmed.clear();
    for(const auto &v:recovered["steps"].toArray()) {const auto r=v.toObject();if(r["confirmedCurrentRun"].toBool()) confirmed[r["step"].toInt()]=r;}
    expectedIdentity={recovered["model"].toString(),recovered["serial"].toString(),recovered["firmware"].toString(),true};
    active=true;interrupted=true;status="UNKNOWN";verdict="INCOMPLETE";phase="executing";engine.setExclusive(true);
    notify(QStringLiteral("Essai interrompu au redémarrage. Utilisez STOP physique puis reconnectez le même testeur et vérifiez TEST OFF."));
}
