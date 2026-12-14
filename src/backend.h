#pragma once
#include "testcontroller.h"
#include "cloudsync.h"
#include <QSettings>
#include <memory>

class Backend final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)
    Q_PROPERTY(QVariantList ports READ ports NOTIFY portsChanged)
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
    Q_PROPERTY(QVariantMap detail READ detail NOTIFY detailChanged)
    Q_PROPERTY(QVariantList catalog READ catalog CONSTANT)
    Q_PROPERTY(QString logText READ logText NOTIFY logChanged)
    Q_PROPERTY(QString logHex READ logHex NOTIFY logChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(QString cloudStatus READ cloudStatus NOTIFY cloudChanged)
public:
    Backend(QString dataDirectory,bool simulation,QObject *parent=nullptr);
    QVariantMap state() const;
    QVariantMap settings() const;
    QVariantList ports() const { return portList; }
    QVariantList history() const { return historyList; }
    QVariantMap detail() const { return detailMap; }
    QVariantList catalog() const { return catalogList; }
    QString logText() const { return engine.logText(); }
    QString logHex() const { return engine.logHex(); }
    QString message() const { return lastMessage; }
    QString cloudStatus() const { return cloud.status(); }
    Q_INVOKABLE void refreshPorts();
    Q_INVOKABLE bool chooseProfile(QString mode);
    Q_INVOKABLE bool saveSettings(QString port,int baud,QString scenario);
    Q_INVOKABLE void connectTester();
    Q_INVOKABLE void disconnectTester();
    Q_INVOKABLE void testConnection();
    Q_INVOKABLE bool validateId(QString id);
    Q_INVOKABLE void editId();
    Q_INVOKABLE bool configureProgram(QString mode,QString program,QString steps);
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void checkState();
    Q_INVOKABLE void readResults();
    Q_INVOKABLE void continueHold();
    Q_INVOKABLE void observeHold();
    Q_INVOKABLE void simulatePhysicalStop();
    Q_INVOKABLE void searchHistory(QString id={});
    Q_INVOKABLE void selectTest(QString id);
    Q_INVOKABLE bool exportJson(QUrl destination);
    Q_INVOKABLE void sendCommand(QString command);
    Q_INVOKABLE bool setVoltageValidation(bool validated);
    Q_INVOKABLE bool configureCloud(QString url,QString contract,bool enabled);
    TestController &controller() { return *test; }
    Store &database() { return store; }
    SimulatorTransport &simulator() { return sim; }
signals:
    void changed(); void settingsChanged(); void portsChanged(); void historyChanged(); void detailChanged();
    void logChanged(); void messageChanged(); void cloudChanged();
private:
    void tell(QString message);
    void loadProfile();
    void identify();
    QString validationKey() const;
    QString directory,profile="USB",port,scenario="PASS",lastMessage;
    int baud=115200;
    bool simulation=false;
    Store store;
    CommandEngine engine;
    SerialTransport serial;
    SimulatorTransport sim;
    QSettings preferences;
    CloudSync cloud;
    std::unique_ptr<TestController> test;
    QVariantList portList,historyList,catalogList;
    QVariantMap detailMap;
    QString historyFilter;
};
