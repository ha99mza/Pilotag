#pragma once
#include "commandengine.h"
#include "protocol.h"
#include "store.h"
#include <QElapsedTimer>
#include <QSet>

class TestController final : public QObject {
    Q_OBJECT
public:
    TestController(CommandEngine &engine,Store &store,QObject *parent=nullptr);
    QVariantMap state() const;
    bool locked() const { return active; }
    bool canStart() const;
    QString currentTestId() const { return testId; }
    void identified(const Gpt::Identity &identity);
    void disconnected(const QString &reason);
    bool setObjectId(const QString &value);
    void invalidateObject();
    bool configure(QString mode,QString program,QString steps);
    void setConnection(QString mode,QString port,int baud,bool simulation);
    void setVoltageValidated(bool validated) { voltageValidated=validated; }
    void start();
    void stop();
    void checkState();
    void readResults();
    void continueHold();
    void observeHold();
    void recover();
    QString mode() const { return testMode; }
    int programNumber() const { return program.toInt(); }
    QList<int> expectedSteps() const { return expected; }
    QJsonObject recoveryRecord() const { return recovered; }
signals:
    void changed();
    void message(QString text);
private:
    using Reply=std::function<void(bool,QByteArray,QString)>;
    void query(QString command,Reply callback);
    void prepareProgram();
    void baseline(int index);
    void sendStart();
    void pollStep();
    void sample();
    void collect(int index);
    QJsonObject stepResult(int step,const Gpt::Measurement &measurement) const;
    void finalize();
    void failStorage();
    void unknown(QString reason);
    void notify(QString text);
    QString measCommand(int step) const;
    CommandEngine &engine;
    Store &store;
    QTimer pollTimer,sampleTimer,displayTimer;
    QElapsedTimer elapsed;
    Gpt::Identity identity,expectedIdentity;
    Gpt::RunState physical=Gpt::RunState::Unknown;
    bool active=false,objectValid=false,identityReady=false,sawOn=false,stopRequested=false;
    bool interrupted=false,storageOk=true,simulated=false,voltageValidated=false,mayHaveStarted=false;
    QString objectId,testId,testMode="AUTO",program="003",linkMode="USB",port,status="IDLE",verdict="—",phase;
    QString startedAt,finishedAt,notice,voltageText="—",storageText="Base locale prête";
    int baud=115200,currentStep=0;
    qint64 elapsedFinal=0;
    QList<int> expected{1,2};
    QSet<int> witnessed;
    QMap<int,QByteArray> before;
    QMap<int,QJsonObject> confirmed;
    QJsonArray stepResults;
    QJsonObject recovered;
};
