#pragma once
#include <QObject>
#include <QSqlDatabase>
#include <QJsonObject>
#include <QJsonArray>

class Store final : public QObject {
    Q_OBJECT
public:
    explicit Store(QObject *parent=nullptr);
    ~Store() override;
    bool open(const QString &file);
    bool writable();
    QString error() const { return lastError; }
    QString path() const { return filePath; }
    bool beginTest(const QJsonObject &test);
    bool updateTest(const QString &id,const QString &status,const QString &verdict,const QString &finished, bool reconcile);
    bool addStep(const QString &id,const QJsonObject &step);
    bool addSample(const QString &id,const QJsonObject &sample);
    bool amendSample(const QString &id,const QJsonObject &sample);
    QJsonObject test(const QString &id) const;
    QJsonArray history(const QString &objectId={}) const;
    QJsonObject recover();
    QJsonArray pendingSync() const;
    bool markSynced(const QString &id);
signals:
    void changed();
    void failure(QString error);
private:
    bool execute(const QString &sql,const QVariantList &args={});
    QSqlDatabase db;
    QString connection,filePath,lastError;
};
