#include "commandengine.h"
#include "protocol.h"
#include <QRegularExpression>

CommandEngine::CommandEngine(QObject *p):QObject(p) {
    deadline.setSingleShot(true); connect(&deadline,&QTimer::timeout,this,&CommandEngine::timeout);
}
void CommandEngine::setJournalPath(const QString &path) {
    journal.setFileName(path);
    if(!journal.open(QIODevice::Append|QIODevice::Text)) log("ERR",{},QStringLiteral("Journal disque inaccessible : ")+journal.errorString());
}
void CommandEngine::attach(Transport *t) {
    reset(); if(wire) disconnect(wire,nullptr,this,nullptr); wire=t;
    connect(wire,&Transport::received,this,&CommandEngine::receive);
    connect(wire,&Transport::transmitted,this,[this](QByteArray bytes){
        log("TX",bytes,current.source); if(!busy) return;
        sent+=bytes.size();
        if(sent>=current.text.toLatin1().size()+2) {
            emit transmitted(current.text);
            if(!current.query) finish(true);
        }
    });
    connect(wire,&Transport::fault,this,[this](QString e){
        if(resetting) return;
        log("ERR",{},e); reset(); if(wire) wire->close(); emit linkFault(e);
    });
}
void CommandEngine::log(QString d,QByteArray b,QString note) {
    const QString prefix=Gpt::utcNow()+"  "+d+"  ";
    QString escaped=QString::fromLatin1(b); escaped.replace('\r',"\\r").replace('\n',"\\n");
    lines.append(prefix+escaped+(note.isEmpty()?"":"  ["+note+"]"));
    hexLines.append(prefix+QString::fromLatin1(b.toHex(' ').toUpper())+"  "+note);
    while(lines.size()>2000) { lines.removeFirst(); hexLines.removeFirst(); }
    if(journal.isOpen()) { journal.write((lines.last()+" | HEX "+QString::fromLatin1(b.toHex(' ').toUpper())+'\n').toUtf8()); journal.flush(); }
    emit logChanged();
}
bool CommandEngine::submit(Command c,bool priority) {
    const auto bytes=c.text.toLatin1();
    bool ascii=!c.text.isEmpty() && c.text.size()<=256;
    for(QChar ch:c.text) if(ch.unicode()<32 || ch.unicode()>126 || ch==';') ascii=false;
    QString error;
    if(!ascii) error=QStringLiteral("Une seule commande ASCII est autorisée, sans CR, LF ni point-virgule.");
    else if(!connected()) error=QStringLiteral("Port déconnecté.");
    else if(reserved && c.source!="controller" && c.source!="identity") error=QStringLiteral("Console réservée au contrôleur pendant l’essai ou sa réconciliation.");
    else if(queue.size()>=64) error=QStringLiteral("File de commandes pleine.");
    if(!error.isEmpty()) { log("ERR",bytes,error); if(c.done) c.done(false,{},error); return false; }
    if(priority) queue.prepend(c); else queue.enqueue(c);
    QTimer::singleShot(0,this,&CommandEngine::pump); return true;
}
void CommandEngine::pump() {
    if(busy || resetting || queue.isEmpty() || !connected()) return;
    current=queue.dequeue(); busy=true; sent=0; response.clear();
    deadline.start(current.timeoutMs);
    wire->write(current.text.toLatin1()+"\r\n");
}
void CommandEngine::receive(QByteArray b) {
    log("RX",b); buffer+=b;
    if(buffer.size()>65536) { timeout(); return; }
    while(buffer.contains('\n')) {
        const int n=buffer.indexOf('\n'); QByteArray line=buffer.left(n).trimmed(); buffer.remove(0,n+1);
        if(line.isEmpty()) continue;
        // TESTok:RETurn can generate unsolicited OK. It is never a query answer.
        if(line=="OK") { log("EVENT",line,"fin signalée, état à vérifier"); continue; }
        if(!busy || !current.query) { log("EVENT",line,"réponse hors requête"); continue; }
        response+=line+'\n';
        const auto c=current.text.toUpper().remove(' ');
        bool complete=true;
        if(c=="SWEEP0:DATA:SHOW?") complete=line=="END";
        if(QRegularExpression("^AUTO\\d+:PAGE:SHOW\\?$").match(c).hasMatch()) complete=response.contains("16:");
        if(QRegularExpression("^MANU\\d+:EDIT:SHOW\\?$").match(c).hasMatch()) complete=response.contains("T=");
        if(complete) finish(true,response.trimmed());
    }
}
void CommandEngine::finish(bool ok,QByteArray reply,QString e) {
    if(!busy) return;
    deadline.stop(); const auto callback=current.done;
    busy=false; current={}; response.clear(); sent=0;
    if(callback) callback(ok,reply,e);
    QTimer::singleShot(0,this,&CommandEngine::pump);
}
void CommandEngine::cancelQueued(const QString &reason) {
    const auto old=queue; queue.clear();
    for(const auto &c:old) if(c.done) c.done(false,{},reason);
}
void CommandEngine::reset() {
    resetting=true; deadline.stop();
    const auto cb=busy?current.done:std::function<void(bool,QByteArray,QString)>();
    busy=false; current={}; buffer.clear(); response.clear();
    const auto old=queue; queue.clear();
    if(cb) cb(false,{},QStringLiteral("Liaison réinitialisée."));
    for(const auto &c:old) if(c.done) c.done(false,{},QStringLiteral("Liaison réinitialisée."));
    resetting=false;
}
void CommandEngine::timeout() {
    const bool query=current.query;
    const QString e=QStringLiteral("Délai d’attente expiré : ")+current.text;
    log("TIMEOUT",{},e);
    // A query timeout destroys reply attribution. Close the session so a late line
    // cannot become the answer to a subsequent command. Never retry a setter.
    if(query && wire) wire->close();
    finish(false,{},e);
    if(query) { cancelQueued(e); buffer.clear(); emit linkFault(e+QStringLiteral(" — reconnecter le même port.")); }
}
