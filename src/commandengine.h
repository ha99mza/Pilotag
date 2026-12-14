#pragma once
#include "transport.h"
#include <QTimer>
#include <QQueue>
#include <QFile>
#include <functional>

struct Command {
    QString text;
    bool query=false;
    QString source="controller";
    int timeoutMs=1500;
    std::function<void(bool,QByteArray,QString)> done;
};
class CommandEngine final : public QObject {
    Q_OBJECT
public:
    explicit CommandEngine(QObject *parent=nullptr);
    void attach(Transport *transport);
    bool submit(Command command,bool priority=false);
    void cancelQueued(const QString &reason=QStringLiteral("Lecture annulée par l’arrêt."));
    void reset();
    bool idle() const { return !busy && queue.isEmpty(); }
    bool connected() const { return wire && wire->isOpen(); }
    void setExclusive(bool exclusive) { reserved=exclusive; }
    void setJournalPath(const QString &path);
    QString logText() const { return lines.join('\n'); }
    QString logHex() const { return hexLines.join('\n'); }
signals:
    void logChanged();
    void linkFault(QString message);
    void transmitted(QString command);
private:
    void pump();
    void receive(QByteArray bytes);
    void finish(bool ok,QByteArray reply={},QString error={});
    void timeout();
    void log(QString direction,QByteArray bytes,QString note={});
    Transport *wire=nullptr;
    QTimer deadline;
    QQueue<Command> queue;
    Command current;
    QByteArray buffer, response;
    qint64 sent=0;
    bool busy=false,reserved=false,resetting=false;
    QStringList lines,hexLines;
    QFile journal;
};
