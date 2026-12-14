#include "cloudsync.h"
#include <QNetworkReply>
#include <QJsonDocument>
#include <QNetworkRequest>

CloudSync::CloudSync(Store &s,QObject *p):QObject(p),store(s) {
    retry.setSingleShot(true); connect(&retry,&QTimer::timeout,this,&CloudSync::sync);
    connect(&store,&Store::changed,this,[this]{ if(enabled && !busy && !retry.isActive()) retry.start(1500); });
}
bool CloudSync::configure(QUrl url,QString contract,bool on) {
    if(busy) { state=QStringLiteral("Attendez la fin de l’envoi en cours."); emit changed(); return false; }
    if(on && (url.scheme()!="https" || url.host().isEmpty() || !url.userInfo().isEmpty() || url.hasFragment() || contract!="pilotage-json-v1")) {
        state=QStringLiteral("URL HTTPS sans identifiants et contrat pilotage-json-v1 requis."); emit changed(); return false;
    }
    endpoint=url; enabled=on; failures=0; retry.stop();
    state=on?QStringLiteral("Synchronisation prête"):QStringLiteral("Cloud désactivé · stockage local autonome");
    emit changed(); if(on) retry.start(100); return true;
}
void CloudSync::sync() {
    if(!enabled || busy) return;
    const auto pending=store.pendingSync();
    if(pending.isEmpty()) { state=QStringLiteral("Tous les essais terminés sont synchronisés"); emit changed(); return; }
    const auto record=pending.first().toObject(); const auto id=record["testId"].toString();
    QNetworkRequest request(endpoint);
    request.setHeader(QNetworkRequest::ContentTypeHeader,"application/json");
    request.setRawHeader("Idempotency-Key",id.toUtf8());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(15000);
    const auto token=qgetenv("PILOTAGE_API_TOKEN");
    if(!token.isEmpty()) request.setRawHeader("Authorization","Bearer "+token);
    busy=true; state=QStringLiteral("Envoi de l’essai ")+id; emit changed();
    auto *reply=network.post(request,QJsonDocument(record).toJson(QJsonDocument::Compact));
    connect(reply,&QNetworkReply::finished,this,[this,reply,id]{
        busy=false; const int code=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto ack=QJsonDocument::fromJson(reply->readAll()).object();
        const bool ok=reply->error()==QNetworkReply::NoError && code>=200 && code<300 && ack["testId"].toString()==id;
        if(ok && store.markSynced(id)) { failures=0; state=QStringLiteral("Essai synchronisé"); retry.start(500); }
        else { ++failures; state=QStringLiteral("Envoi différé : réponse HTTPS ou accusé de réception invalide (HTTP %1). Données conservées.").arg(code); retry.start(qMin(300000,1000*(1<<qMin(failures,8)))); }
        reply->deleteLater(); emit changed();
    });
}
