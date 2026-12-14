#include "transport.h"
#include <QTimer>
#include <QRegularExpression>

SerialTransport::SerialTransport(QObject *p):Transport(p) {
    connect(&serial,&QSerialPort::readyRead,this,[this]{ emit received(serial.readAll()); });
    connect(&serial,&QSerialPort::bytesWritten,this,[this](qint64 n){
        const auto bytes=pending.left(n); pending.remove(0,n); if(!bytes.isEmpty()) emit transmitted(bytes);
    });
    connect(&serial,&QSerialPort::errorOccurred,this,[this](QSerialPort::SerialPortError e){
        if(e!=QSerialPort::NoError && !closing) emit fault(QStringLiteral("Port absent, occupé ou inaccessible : ")+serial.errorString());
    });
}
bool SerialTransport::open(const QString &port,int baud) {
    close(); serial.setPortName(port); serial.setBaudRate(baud);
    serial.setDataBits(QSerialPort::Data8); serial.setParity(QSerialPort::NoParity);
    serial.setStopBits(QSerialPort::OneStop); serial.setFlowControl(QSerialPort::NoFlowControl);
    const bool ok=serial.open(QIODevice::ReadWrite);
    if(ok) serial.clear();
    return ok;
}
void SerialTransport::close() { closing=true; serial.close(); pending.clear(); closing=false; }
void SerialTransport::write(const QByteArray &bytes) {
    pending.append(bytes);
    if(serial.write(bytes)!=bytes.size()) { pending.clear(); emit fault(QStringLiteral("Écriture série incomplète.")); }
}
SimulatorTransport::SimulatorTransport(QObject *p):Transport(p) {}
bool SimulatorTransport::open(const QString &,int) { opened=true; ++generation; return true; }
void SimulatorTransport::close() { opened=false; ++generation; } // The instrument keeps running on link loss.
void SimulatorTransport::configure(QString m,int p,QList<int> s,QString sc) {
    mode=m; program=p; steps=s; scenario=sc;
}
void SimulatorTransport::reply(QByteArray bytes) {
    bytes+="\r\n"; const int g=generation, cut=qMax(1,int(bytes.size()/2));
    QTimer::singleShot(8,this,[this,g,bytes,cut]{ if(opened && g==generation) emit received(bytes.left(cut)); });
    QTimer::singleShot(16,this,[this,g,bytes,cut]{ if(opened && g==generation) emit received(bytes.mid(cut)); });
}
void SimulatorTransport::update() {
    if(!running || held) return;
    if(scenario=="LINK_LOSS" && clock.elapsed()>duration/2) { close(); emit fault(QStringLiteral("Coupure simulée.")); return; }
    if(clock.elapsed()<duration) return;
    const int s=steps.value(index,1);
    if(scenario!="STALE" && !(scenario=="INCOMPLETE" && index==steps.size()-1)) {
        const auto verdict=(scenario=="FAIL" && index==0)?"FAIL":"PASS";
        results[s]=QByteArray("ACW,")+verdict+",1.000kV,0.013mA,T=001.6S";
    }
    ++index;
    if(index>=steps.size() || scenario=="FAIL") { running=false; return; }
    if(scenario=="HOLD") { held=true; return; }
    clock.restart();
}
QByteArray SimulatorTransport::result(int s) const {
    if(running && !held && steps.value(index)==s && scenario!="STALE")
        return QByteArray("ACW,TEST,")+QByteArray::number(qMin(1.,clock.elapsed()/800.),'f',3)+"kV,0.013mA,T="+QByteArray::number(clock.elapsed()/1000.,'f',1)+"S";
    return results.value(s,"ACW,VIEW,1.000kV,0.000mA,T=000.0S");
}
void SimulatorTransport::write(const QByteArray &bytes) {
    if(!opened) { emit fault(QStringLiteral("Simulateur déconnecté.")); return; }
    const int g=generation;
    QTimer::singleShot(0,this,[this,g,bytes]{
        if(!opened || g!=generation) return;
        emit transmitted(bytes);
        const QString c=QString::fromLatin1(bytes).trimmed().toUpper();
        if(c==dropNext) { dropNext.clear(); return; }
        update(); if(!opened) return;
        if(c=="*IDN?") { reply("GPT-9803,SIM000000001,SIM-1.0"); return; }
        if(c=="FUNC:TEST ON") {
            if(held) { held=false; clock.restart(); return; }
            ++starts; index=0; running=true; held=false; clock.restart();
            if(scenario=="STALE") for(int s:steps) results[s]="ACW,PASS,1.000kV,0.013mA,T=001.6S";
            return;
        }
        if(c=="FUNC:TEST OFF") { running=false; held=false; return; }
        if(c=="FUNC:TEST?") { reply(held?"TEST HOLD":running?"TEST ON":"TEST OFF"); return; }
        if(c=="MAIN:FUNC?") { reply(mode.toLatin1()+" MODE"); return; }
        if(c=="AUTO:STEP?" || c=="MANU:STEP?") { reply(QByteArray::number(program)); return; }
        if(c=="*SRE?") { reply(QByteArray::number(running && scenario!="STALE"?steps.value(index):0)); return; }
        const auto meas=QRegularExpression("^MEAS(\\d*)\\?$").match(c);
        if(meas.hasMatch()) { reply(result(meas.captured(1).isEmpty()?1:meas.captured(1).toInt())); return; }
        if(c=="SYST:ERR?") { reply("0,No Error"); return; }
        if(c=="TEST:RET?" || c=="SYST:CONT:INT?") { reply("OFF"); return; }
        if(c=="INT:PIN?") { reply("PIN ON"); return; }
        // Generic settings are deliberately not emulated as successful.
        if(c.endsWith('?')) reply("20,Command Error");
    });
}
