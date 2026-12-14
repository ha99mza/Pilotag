#include <QtTest>
#include <QTemporaryDir>
#include <QSignalSpy>
#include <QJsonDocument>
#include <QFile>
#include "backend.h"

class CoreTests : public QObject {
    Q_OBJECT
private slots:
    void identity();
    void measurement();
    void objectIds();
    void fragmentedSerialAndLogging();
    void timeoutClosesSession();
    void priorityStop();
    void connectionOnlyIdentifies();
    void autoPass();
    void manualPass();
    void autoFail();
    void stopAndLocks();
    void staleResults();
    void incompleteResults();
    void holdContinuesExplicitly();
    void lossAndReconnection();
    void restartRecovery();
    void sqliteAndExport();
    void profiles();
    void invalidConsoleCommands();
    void catalog();
    void startWriteTimeoutNeverRetries();
    void repeatedObjectAndIdenticalResults();
    void unavailableDatabasePreventsStart();
    void cloudContractValidation();
};
class MissingStartWriteAck final : public Transport {
public:
    SimulatorTransport instrument;
    QStringList writes;
    MissingStartWriteAck() {
        instrument.setStepDuration(5000);
        connect(&instrument,&Transport::received,this,&Transport::received);
        connect(&instrument,&Transport::fault,this,&Transport::fault);
        connect(&instrument,&Transport::transmitted,this,[this](QByteArray b){if(!b.startsWith("FUNC:TEST ON")) emit transmitted(b);});
    }
    bool open(const QString &p,int b) override {return instrument.open(p,b);}
    void close() override {instrument.close();}
    bool isOpen() const override {return instrument.isOpen();}
    void write(const QByteArray &b) override {writes<<QString::fromLatin1(b).trimmed();instrument.write(b);}
};
void CoreTests::identity() {
    const auto id=Gpt::identify("GPT-9803, 001234567890, V3.14\r\n");QVERIFY(id.valid);QCOMPARE(id.serial,QString("001234567890"));
    QVERIFY(Gpt::identify("GW INSTEK,GPT-9803,123,V3.14").valid);
    QVERIFY(!Gpt::identify("GPT-9804,123,V3.14").valid);QVERIFY(!Gpt::identify("GPT-9803,,").valid);
    QCOMPARE(Gpt::runState("TEST OFF"),Gpt::RunState::Off);QCOMPARE(Gpt::runState("FAIL"),Gpt::RunState::Unknown);
}
void CoreTests::measurement() {
    const auto m=Gpt::measurement("ACW,FAIL,0.024kV,0.013 mA ,R=000.1S");QVERIFY(m.valid);QCOMPARE(*m.reportedVoltageV,24.);QCOMPARE(*m.currentA,0.000013);QCOMPARE(m.judgment,QString("FAIL"));
    auto r=Gpt::measurement("IR,TEST,0.250kV,----Mohm,T=000.2S");QVERIFY(r.valid);QVERIFY(!r.resistanceOhm);
    r=Gpt::measurement("IR,PASS,0.500kV,2.5G ohm,T=001.0S");QCOMPARE(*r.resistanceOhm,2.5e9);
    QVERIFY(!Gpt::measurement("GB,PASS,1A,1ohm,T=1S").valid);
    QVERIFY(!Gpt::measurement("ACW,PASS,nankV,1mA,T=1S").valid);
    QVERIFY(Gpt::sameMeasurement(m,Gpt::measurement("ACW, FAIL,24 V,13uA,R=0.1 S")));
}
void CoreTests::objectIds() {
    QVERIFY(Gpt::validObjectId("000001"));QVERIFY(Gpt::validObjectId("REF-01/A"));
    QVERIFY(!Gpt::validObjectId(""));QVERIFY(!Gpt::validObjectId(" ID"));QVERIFY(!Gpt::validObjectId("ABC\r\n"));QVERIFY(!Gpt::validObjectId(QString(129,'A')));
}
void CoreTests::fragmentedSerialAndLogging() {
    SimulatorTransport wire;CommandEngine engine;engine.attach(&wire);wire.open("",115200);
    bool done=false;QByteArray reply;engine.submit({"*IDN?",true,"controller",500,[&](bool ok,QByteArray r,QString){done=ok;reply=r;}});
    QTRY_VERIFY(done);QVERIFY(Gpt::identify(reply).valid);QVERIFY(engine.logHex().contains("2A 49 44 4E 3F 0D 0A"));QVERIFY(engine.logText().contains("RX"));
}
void CoreTests::timeoutClosesSession() {
    SimulatorTransport wire;CommandEngine engine;engine.attach(&wire);wire.open("",115200);wire.setDropNext("*IDN?");
    bool failed=false;engine.submit({"*IDN?",true,"controller",30,[&](bool ok,QByteArray,QString){failed=!ok;}});
    QTRY_VERIFY(failed);QVERIFY(!wire.isOpen());QVERIFY(engine.logText().contains("TIMEOUT"));
}
void CoreTests::priorityStop() {
    SimulatorTransport wire;CommandEngine engine;engine.attach(&wire);wire.open("",115200);QStringList tx;
    connect(&engine,&CommandEngine::transmitted,this,[&](QString s){tx<<s;});
    engine.submit({"*IDN?",true});QTRY_COMPARE(tx.size(),1);
    engine.submit({"MEAS1?",true});engine.submit({"MEAS2?",true});engine.submit({"FUNC:TEST OFF",false},true);
    QTRY_COMPARE(tx.size(),4);QCOMPARE(tx[1],QString("FUNC:TEST OFF"));
}
static void prepare(Backend &b) { b.connectTester(); }
void CoreTests::connectionOnlyIdentifies() {
    QTemporaryDir d;Backend b(d.path(),true);b.testConnection();QTRY_VERIFY(b.state()["identified"].toBool());
    QVERIFY(!b.logText().contains("FUNC:TEST"));QVERIFY(!b.state()["canStart"].toBool());b.validateId("000123");QCOMPARE(b.simulator().startCount(),0);
    b.checkState();QTRY_VERIFY(b.state()["canStart"].toBool());QCOMPARE(b.state()["objectId"].toString(),QString("000123"));
}
void CoreTests::autoPass() {
    QTemporaryDir d;Backend b(d.path(),true);prepare(b);QTRY_VERIFY(b.state()["identified"].toBool());b.checkState();b.validateId("0009");QTRY_VERIFY(b.state()["canStart"].toBool());b.start();
    QVERIFY(b.state()["active"].toBool());QVERIFY(!b.database().test(b.controller().currentTestId()).isEmpty());
    QTRY_VERIFY_WITH_TIMEOUT(!b.state()["active"].toBool(),8000);QCOMPARE(b.state()["verdict"].toString(),QString("PASS"));
    const auto t=b.database().test(b.controller().currentTestId());QCOMPARE(t["steps"].toArray().size(),2);QVERIFY(t["samples"].toArray().size()>=2);QCOMPARE(t["objectId"].toString(),QString("0009"));
    bool measured=false;for(const auto &v:t["samples"].toArray()) {const auto p=v.toObject();if(p["voltageV"].isDouble()) {measured=true;QCOMPARE(p["quality"].toString(),QString("simulated"));QVERIFY(p["currentA"].isDouble());}}
    QVERIFY(measured);
    QCOMPARE(b.simulator().startCount(),1);QVERIFY(!b.state()["canStart"].toBool());
}
void CoreTests::manualPass() {
    QTemporaryDir d;Backend b(d.path(),true);QVERIFY(b.configureProgram("MANU","007",""));prepare(b);QTRY_VERIFY(b.state()["identified"].toBool());b.controller().setVoltageValidated(false);b.checkState();b.validateId("0007");QTRY_VERIFY(b.state()["canStart"].toBool());b.start();
    QTRY_VERIFY_WITH_TIMEOUT(!b.state()["active"].toBool(),5000);QCOMPARE(b.state()["verdict"].toString(),QString("PASS"));
    const auto points=b.database().test(b.controller().currentTestId())["samples"].toArray();QVERIFY(!points.isEmpty());
    for(const auto &v:points) QVERIFY(v.toObject()["voltageV"].isNull());
}
void CoreTests::autoFail() {
    QTemporaryDir d;Backend b(d.path(),true);b.saveSettings("SIM",115200,"FAIL");prepare(b);QTRY_VERIFY(b.state()["identified"].toBool());b.checkState();b.validateId("fail");QTRY_VERIFY(b.state()["canStart"].toBool());b.start();
    QTRY_VERIFY_WITH_TIMEOUT(!b.state()["active"].toBool(),6000);QCOMPARE(b.state()["verdict"].toString(),QString("FAIL"));
}
void CoreTests::stopAndLocks() {
    QTemporaryDir d;Backend b(d.path(),true);prepare(b);QTRY_VERIFY(b.state()["identified"].toBool());b.checkState();b.validateId("locked");QTRY_VERIFY(b.state()["canStart"].toBool());b.start();
    QVERIFY(!b.validateId("replacement"));QVERIFY(!b.chooseProfile("RS-232"));QVERIFY(!b.saveSettings("COM9",9600,"PASS"));b.sendCommand("MAIN:FUNC MANU");QVERIFY(!b.logText().contains("MAIN:FUNC MANU"));
    b.stop();QCOMPARE(b.state()["status"].toString(),QString("STOP_REQUESTED"));QTRY_VERIFY_WITH_TIMEOUT(!b.state()["active"].toBool(),5000);QCOMPARE(b.state()["status"].toString(),QString("INTERRUPTED"));QVERIFY(b.state()["verdict"]!="PASS");
}
void CoreTests::staleResults() {
    QTemporaryDir d;Backend b(d.path(),true);b.saveSettings("SIM",115200,"STALE");prepare(b);QTRY_VERIFY(b.state()["identified"].toBool());b.checkState();b.validateId("stale");QTRY_VERIFY(b.state()["canStart"].toBool());b.start();
    QTRY_VERIFY_WITH_TIMEOUT(!b.state()["active"].toBool(),8000);QCOMPARE(b.state()["verdict"].toString(),QString("INCOMPLETE"));
}
void CoreTests::incompleteResults() {
    QTemporaryDir d;Backend b(d.path(),true);b.saveSettings("SIM",115200,"INCOMPLETE");prepare(b);QTRY_VERIFY(b.state()["identified"].toBool());b.checkState();b.validateId("incomplete");QTRY_VERIFY(b.state()["canStart"].toBool());b.start();
    QTRY_VERIFY_WITH_TIMEOUT(!b.state()["active"].toBool(),8000);QCOMPARE(b.state()["verdict"].toString(),QString("INCOMPLETE"));
}
void CoreTests::holdContinuesExplicitly() {
    QTemporaryDir d;Backend b(d.path(),true);b.saveSettings("SIM",115200,"HOLD");prepare(b);QTRY_VERIFY(b.state()["identified"].toBool());b.checkState();b.validateId("hold");QTRY_VERIFY(b.state()["canStart"].toBool());b.start();
    QTRY_COMPARE_WITH_TIMEOUT(b.state()["status"].toString(),QString("HOLD"),5000);QCOMPARE(b.simulator().startCount(),1);b.continueHold();
    QTRY_VERIFY_WITH_TIMEOUT(!b.state()["active"].toBool(),6000);QCOMPARE(b.state()["verdict"].toString(),QString("PASS"));QCOMPARE(b.simulator().startCount(),1);
}
void CoreTests::lossAndReconnection() {
    QTemporaryDir d;Backend b(d.path(),true);b.saveSettings("SIM",115200,"LINK_LOSS");prepare(b);QTRY_VERIFY(b.state()["identified"].toBool());b.checkState();b.validateId("loss");QTRY_VERIFY(b.state()["canStart"].toBool());b.start();
    QTRY_VERIFY_WITH_TIMEOUT(!b.state()["connected"].toBool(),5000);QVERIFY(b.state()["active"].toBool());QVERIFY(b.message().contains("STOP physique"));QCOMPARE(b.simulator().startCount(),1);
    b.simulatePhysicalStop();b.connectTester();QTRY_VERIFY(b.state()["identified"].toBool());QCOMPARE(b.simulator().startCount(),1);b.stop();QTRY_VERIFY(!b.state()["active"].toBool());QCOMPARE(b.state()["verdict"].toString(),QString("INCOMPLETE"));
}
void CoreTests::restartRecovery() {
    QTemporaryDir d;QString id;
    { Backend b(d.path(),true);prepare(b);QTRY_VERIFY(b.state()["identified"].toBool());b.checkState();b.validateId("restart");QTRY_VERIFY(b.state()["canStart"].toBool());b.start();id=b.controller().currentTestId();QTRY_COMPARE(b.simulator().startCount(),1); }
    Backend b(d.path(),true);QVERIFY(b.state()["active"].toBool());QCOMPARE(b.database().test(id)["status"].toString(),QString("INTERRUPTED"));QVERIFY(!b.chooseProfile("RS-232"));
    b.connectTester();QTRY_VERIFY(b.state()["identified"].toBool());QCOMPARE(b.simulator().startCount(),0);b.checkState();QTRY_VERIFY(!b.state()["active"].toBool());QCOMPARE(b.database().test(id)["verdict"].toString(),QString("INCOMPLETE"));
}
void CoreTests::sqliteAndExport() {
    QTemporaryDir d;Backend b(d.path(),true);auto &s=b.database();QVERIFY(s.writable());
    QJsonObject t{{"testId","abc"},{"objectId","0001"},{"startedAt",Gpt::utcNow()}};QVERIFY(s.beginTest(t));QVERIFY(!s.beginTest(t));
    QVERIFY(s.addSample("abc",QJsonObject{{"timestamp",Gpt::utcNow()},{"elapsedMs",1000},{"step",QJsonValue(QJsonValue::Null)},{"voltageV",QJsonValue(QJsonValue::Null)},{"quality","unavailable"}}));
    QVERIFY(s.updateTest("abc","INTERRUPTED","INCOMPLETE",Gpt::utcNow(),false));QCOMPARE(s.history("0001").size(),1);QCOMPARE(s.history().size(),1);QCOMPARE(b.history().size(),1);QCOMPARE(s.pendingSync().size(),1);
    b.selectTest("abc");QVERIFY(b.exportJson(QUrl::fromLocalFile(d.path()+"/result.json")));QFile f(d.path()+"/result.json");QVERIFY(f.open(QIODevice::ReadOnly));auto json=QJsonDocument::fromJson(f.readAll()).object();
    for(auto key:{"schemaVersion","testId","objectId","startedAt","finishedAt","status","verdict","steps","samples"}) QVERIFY(json.contains(key));
    QVERIFY(json["samples"].toArray()[0].toObject()["voltageV"].isNull());QVERIFY(s.markSynced("abc"));QVERIFY(s.pendingSync().isEmpty());
}
void CoreTests::profiles() {
    QTemporaryDir d;Backend b(d.path(),true);QVERIFY(b.saveSettings("COM6",9600,"PASS"));QCOMPARE(b.settings()["baud"].toInt(),115200);
    QVERIFY(b.chooseProfile("RS-232"));QVERIFY(b.saveSettings("/dev/serial/by-id/test",19200,"PASS"));QVERIFY(b.chooseProfile("USB"));QCOMPARE(b.settings()["port"].toString(),QString("COM6"));
    QVERIFY(b.chooseProfile("RS-232"));QCOMPARE(b.settings()["baud"].toInt(),19200);QCOMPARE(b.settings()["port"].toString(),QString("/dev/serial/by-id/test"));
}
void CoreTests::invalidConsoleCommands() {
    QTemporaryDir d;Backend b(d.path(),true);prepare(b);QTRY_VERIFY(b.state()["identified"].toBool());
    for(auto c:{"FUNC:TEST ON","FUNCTION:TEST ON",":FUNCTION:TEST ON","MAIN:FUNC MANU;FUNC:TEST ON","*IDN?\r\nFUNC:TEST ON","MANU:GB:CURR 3","SWEEP0:DATA:SHOW?"}) b.sendCommand(c);
    QTest::qWait(100);QCOMPARE(b.simulator().startCount(),0);QVERIFY(!b.logText().contains("TX  FUNC:TEST ON"));
}
void CoreTests::catalog() {
    QTemporaryDir d;Backend b(d.path(),true);QCOMPARE(b.catalog().size(),69);int supported=0;
    for(const auto &v:b.catalog()) {const auto c=v.toMap();QVERIFY(c.contains("parameters"));QVERIFY(c.contains("response"));QVERIFY(c.contains("page"));if(c["support"]=="documented") {++supported;QVERIFY(!c["command"].toString().contains(":GB:"));QVERIFY(!c["command"].toString().startsWith("SWEEP"));}}
    QCOMPARE(supported,57);
}
void CoreTests::startWriteTimeoutNeverRetries() {
    QTemporaryDir d;Store store;QVERIFY(store.open(d.path()+"/test.sqlite"));CommandEngine engine;MissingStartWriteAck wire;engine.attach(&wire);wire.open("SIM",115200);
    TestController c(engine,store);c.setConnection("USB","SIM",115200,true);c.identified(Gpt::identify("GPT-9803,SIM000000001,SIM-1.0"));
    c.checkState();c.setObjectId("timeout");QTRY_VERIFY(c.canStart());c.start();
    QTRY_VERIFY_WITH_TIMEOUT(engine.logText().contains("TIMEOUT"),4000);
    QTRY_VERIFY(wire.writes.count("FUNC:TEST?")>=3);QCOMPARE(wire.writes.count("FUNC:TEST ON"),1);QCOMPARE(wire.instrument.startCount(),1);
    c.stop();QTRY_VERIFY(!c.locked());QCOMPARE(wire.writes.count("FUNC:TEST ON"),1);
}
void CoreTests::repeatedObjectAndIdenticalResults() {
    QTemporaryDir d;Backend b(d.path(),true);b.configureProgram("MANU","003","");prepare(b);QTRY_VERIFY(b.state()["identified"].toBool());b.checkState();
    b.validateId("000same");QTRY_VERIFY(b.state()["canStart"].toBool());b.start();const auto first=b.controller().currentTestId();
    QTRY_VERIFY_WITH_TIMEOUT(!b.state()["active"].toBool(),5000);QCOMPARE(b.state()["verdict"].toString(),QString("PASS"));
    b.validateId("000same");QTRY_VERIFY(b.state()["canStart"].toBool());b.start();const auto second=b.controller().currentTestId();QVERIFY(first!=second);
    QTRY_VERIFY_WITH_TIMEOUT(!b.state()["active"].toBool(),5000);QCOMPARE(b.state()["verdict"].toString(),QString("INCOMPLETE"));QCOMPARE(b.database().history("000same").size(),2);
}
void CoreTests::unavailableDatabasePreventsStart() {
    QTemporaryDir d;QFile blocker(d.path()+"/not-a-directory");QVERIFY(blocker.open(QIODevice::WriteOnly));blocker.write("x");blocker.close();
    Backend b(blocker.fileName(),true);b.connectTester();QTRY_VERIFY(b.state()["identified"].toBool());b.checkState();b.validateId("no-db");QTest::qWait(60);b.start();
    QVERIFY(!b.state()["canStart"].toBool());QCOMPARE(b.simulator().startCount(),0);
}
void CoreTests::cloudContractValidation() {
    QTemporaryDir d;Backend b(d.path(),true);QVERIFY(!b.configureCloud("http://example.invalid/tests","pilotage-json-v1",true));
    QVERIFY(!b.configureCloud("https://example.invalid/tests","unknown-contract",true));
    QVERIFY(!b.configureCloud("https://user:secret@example.invalid/tests","pilotage-json-v1",true));
    QVERIFY(b.configureCloud("","",false));
}
QTEST_GUILESS_MAIN(CoreTests)
#include "core_tests.moc"
