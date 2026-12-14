#pragma once
#include "store.h"
#include <QNetworkAccessManager>
#include <QTimer>
#include <QUrl>

class CloudSync final : public QObject {
    Q_OBJECT
public:
    explicit CloudSync(Store &store,QObject *parent=nullptr);
    bool configure(QUrl url,QString contract,bool enabled);
    QString status() const { return state; }
    void sync();
signals:
    void changed();
private:
    Store &store;
    QNetworkAccessManager network;
    QTimer retry;
    QUrl endpoint;
    QString state=QStringLiteral("Cloud désactivé · stockage local autonome");
    bool enabled=false,busy=false;
    int failures=0;
};
