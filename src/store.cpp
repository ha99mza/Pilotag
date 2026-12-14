#include "store.h"
#include "protocol.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QJsonDocument>
#include <QUuid>
#include <QDir>
#include <QFileInfo>

Store::Store(QObject *p):QObject(p),connection(QUuid::createUuid().toString()) {}
Store::~Store() { db.close(); db=QSqlDatabase(); QSqlDatabase::removeDatabase(connection); }
bool Store::execute(const QString &sql,const QVariantList &args) {
    if(!db.isOpen()) return false;
    QSqlQuery q(db); q.prepare(sql); for(const auto &a:args) q.addBindValue(a);
    if(q.exec()) return true;
    lastError=q.lastError().text(); emit failure(lastError); return false;
}
bool Store::open(const QString &file) {
    filePath=file; QDir().mkpath(QFileInfo(file).absolutePath());
    db=QSqlDatabase::addDatabase("QSQLITE",connection); db.setDatabaseName(file);
    db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=2000");
    if(!db.open()) { lastError=db.lastError().text(); return false; }
    return execute("PRAGMA journal_mode=WAL") && execute("PRAGMA synchronous=FULL") && execute("PRAGMA foreign_keys=ON")
        && execute("CREATE TABLE IF NOT EXISTS tests(testId TEXT PRIMARY KEY, objectId TEXT NOT NULL, startedAt TEXT NOT NULL, finishedAt TEXT, status TEXT NOT NULL, verdict TEXT NOT NULL, reconcile INTEGER NOT NULL DEFAULT 1, synced INTEGER NOT NULL DEFAULT 0, metadata TEXT NOT NULL)")
        && execute("CREATE INDEX IF NOT EXISTS idx_object ON tests(objectId,startedAt)")
        && execute("CREATE TABLE IF NOT EXISTS steps(testId TEXT NOT NULL REFERENCES tests(testId), step INTEGER NOT NULL, data TEXT NOT NULL, PRIMARY KEY(testId,step))")
        && execute("CREATE TABLE IF NOT EXISTS samples(id INTEGER PRIMARY KEY AUTOINCREMENT, testId TEXT NOT NULL REFERENCES tests(testId), elapsedMs INTEGER NOT NULL, data TEXT NOT NULL, UNIQUE(testId,elapsedMs))")
        && execute("CREATE INDEX IF NOT EXISTS idx_samples_test ON samples(testId,id)")
        && execute("CREATE TABLE IF NOT EXISTS health(id INTEGER PRIMARY KEY, value INTEGER)")
        && execute("PRAGMA user_version=1") && writable();
}
bool Store::writable() {
    if(!db.isOpen()) return false;
    if(!db.transaction()) { lastError=db.lastError().text(); return false; }
    const bool ok=execute("INSERT OR REPLACE INTO health VALUES(1,1)");
    if(ok && db.commit()) return true;
    db.rollback(); if(lastError.isEmpty()) lastError=db.lastError().text(); return false;
}
bool Store::beginTest(const QJsonObject &t) {
    const bool ok=execute("INSERT INTO tests(testId,objectId,startedAt,status,verdict,metadata) VALUES(?,?,?,?,?,?)",
        {t["testId"].toString(),t["objectId"].toString(),t["startedAt"].toString(),"STARTING","PENDING",QString::fromUtf8(QJsonDocument(t).toJson(QJsonDocument::Compact))});
    if(ok) emit changed();
    return ok;
}
bool Store::updateTest(const QString &id,const QString &s,const QString &v,const QString &f,bool r) {
    const bool ok=execute("UPDATE tests SET status=?,verdict=?,finishedAt=?,reconcile=?,synced=0 WHERE testId=?",{s,v,f.isEmpty()?QVariant():QVariant(f),r,id});
    if(ok) emit changed();
    return ok;
}
bool Store::addStep(const QString &id,const QJsonObject &s) {
    return execute("INSERT OR REPLACE INTO steps VALUES(?,?,?)",{id,s["step"].toInt(),QString::fromUtf8(QJsonDocument(s).toJson(QJsonDocument::Compact))});
}
bool Store::addSample(const QString &id,const QJsonObject &s) {
    return execute("INSERT INTO samples(testId,elapsedMs,data) VALUES(?,?,?)",{id,s["elapsedMs"].toVariant(),QString::fromUtf8(QJsonDocument(s).toJson(QJsonDocument::Compact))});
}
bool Store::amendSample(const QString &id,const QJsonObject &s) {
    return execute("UPDATE samples SET data=? WHERE testId=? AND elapsedMs=?",{QString::fromUtf8(QJsonDocument(s).toJson(QJsonDocument::Compact)),id,s["elapsedMs"].toVariant()});
}
QJsonObject Store::test(const QString &id) const {
    if(!db.isOpen()) return {};
    QSqlQuery q(db); q.prepare("SELECT metadata,status,verdict,finishedAt,reconcile,synced FROM tests WHERE testId=?"); q.addBindValue(id);
    if(!q.exec() || !q.next()) return {};
    auto t=QJsonDocument::fromJson(q.value(0).toByteArray()).object();
    t["status"]=q.value(1).toString(); t["verdict"]=q.value(2).toString();
    t["finishedAt"]=q.value(3).isNull()?QJsonValue(QJsonValue::Null):QJsonValue(q.value(3).toString());
    t["needsReconciliation"]=q.value(4).toBool(); t["synced"]=q.value(5).toBool(); t["schemaVersion"]=1;
    QJsonArray steps,samples;
    q.prepare("SELECT data FROM steps WHERE testId=? ORDER BY step"); q.addBindValue(id); q.exec();
    while(q.next()) steps.append(QJsonDocument::fromJson(q.value(0).toByteArray()).object());
    q.prepare("SELECT data FROM samples WHERE testId=? ORDER BY id"); q.addBindValue(id); q.exec();
    while(q.next()) samples.append(QJsonDocument::fromJson(q.value(0).toByteArray()).object());
    t["steps"]=steps; t["samples"]=samples; return t;
}
QJsonArray Store::history(const QString &objectId) const {
    if(!db.isOpen()) return {};
    QSqlQuery q(db);
    q.prepare("SELECT testId,objectId,startedAt,status,verdict FROM tests WHERE instr(objectId,COALESCE(?,''))>0 ORDER BY startedAt DESC LIMIT 500"); q.addBindValue(objectId);
    QJsonArray rows; if(!q.exec()) return rows;
    while(q.next()) rows.append(QJsonObject{{"testId",q.value(0).toString()},{"objectId",q.value(1).toString()},{"startedAt",q.value(2).toString()},{"status",q.value(3).toString()},{"verdict",q.value(4).toString()}});
    return rows;
}
QJsonObject Store::recover() {
    if(!db.isOpen()) return {};
    // Unknown physical state survives application restarts; never silently unlock.
    execute("UPDATE tests SET status='INTERRUPTED',verdict='INCOMPLETE',finishedAt=NULL,synced=0 WHERE reconcile=1");
    QSqlQuery q(db); q.exec("SELECT testId FROM tests WHERE reconcile=1 ORDER BY startedAt DESC LIMIT 1");
    return q.next()?test(q.value(0).toString()):QJsonObject{};
}
QJsonArray Store::pendingSync() const {
    if(!db.isOpen()) return {};
    QJsonArray a; QSqlQuery q(db); q.exec("SELECT testId FROM tests WHERE synced=0 AND reconcile=0 AND finishedAt IS NOT NULL ORDER BY startedAt LIMIT 1");
    while(q.next()) a.append(test(q.value(0).toString()));
    return a;
}
bool Store::markSynced(const QString &id) { return execute("UPDATE tests SET synced=1 WHERE testId=?",{id}); }
