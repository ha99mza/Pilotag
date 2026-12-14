#pragma once
#include <QObject>
#include <QSerialPort>
#include <QElapsedTimer>
#include <QMap>

class Transport : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual bool open(const QString &port, int baud) = 0;
    virtual void close() = 0;
    virtual bool isOpen() const = 0;
    virtual void write(const QByteArray &bytes) = 0;
signals:
    void received(QByteArray bytes);
    void transmitted(QByteArray bytes);
    void fault(QString message);
};
class SerialTransport final : public Transport {
    Q_OBJECT
public:
    explicit SerialTransport(QObject *parent=nullptr);
    bool open(const QString &port,int baud) override;
    void close() override;
    bool isOpen() const override { return serial.isOpen(); }
    void write(const QByteArray &bytes) override;
private:
    QSerialPort serial;
    QByteArray pending;
    bool closing=false;
};
class SimulatorTransport final : public Transport {
    Q_OBJECT
public:
    explicit SimulatorTransport(QObject *parent=nullptr);
    bool open(const QString &,int) override;
    void close() override;
    bool isOpen() const override { return opened; }
    void write(const QByteArray &bytes) override;
    void configure(QString mode, int program, QList<int> steps, QString scenario);
    void setStepDuration(int ms) { duration=ms; }
    void setDropNext(QString command) { dropNext=command; }
    void physicalStop() { running=false;held=false; }
    int startCount() const { return starts; }
private:
    void reply(QByteArray bytes);
    void update();
    QByteArray result(int step) const;
    bool opened=false, running=false, held=false;
    int generation=0, duration=1600, starts=0, program=3, index=0;
    QString mode="AUTO", scenario="PASS", dropNext;
    QList<int> steps{1,2};
    QElapsedTimer clock;
    QMap<int,QByteArray> results;
};
