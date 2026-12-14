#include "backend.h"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QCommandLineParser>
#include <QLockFile>
#include <QDir>
#include <QDebug>
#include <QFont>
#include <QTranslator>
#include <QLibraryInfo>
#include <QLocale>
#include <QTimer>
#include <QJsonDocument>
#include <QSaveFile>

int main(int argc,char **argv) {
    QGuiApplication app(argc,argv);
    app.setFont(QFont(
#ifdef Q_OS_WIN
        "Segoe UI"
#else
        "Noto Sans"
#endif
        ,10));
    app.setOrganizationName("Pilotage");app.setApplicationName("PilotageGPT");app.setApplicationVersion("1.0.0");
    QLocale::setDefault(QLocale(QLocale::French,QLocale::France));
    QTranslator translations;
    if(translations.load("qt_fr",QLibraryInfo::path(QLibraryInfo::TranslationsPath))
        || translations.load("qtbase_fr",QLibraryInfo::path(QLibraryInfo::TranslationsPath))) app.installTranslator(&translations);
    QCommandLineParser parser;parser.setApplicationDescription(QStringLiteral("Pilotage du GW Instek GPT-9803"));parser.addHelpOption();parser.addVersionOption();
    parser.addOption({"simulate",QStringLiteral("Utiliser le simulateur, sans ouvrir de port physique.")});
    parser.addOption({"self-check",QStringLiteral("Vérifier le chargement QML et SQLite sans appareil, écrire self-check.json puis quitter.")});
    parser.addOption({"fullscreen",QStringLiteral("Démarrer en plein écran.")});
    parser.addOption({"data-dir",QStringLiteral("Dossier de la base, des journaux et des réglages."),"directory"});parser.process(app);
    const bool simulation=parser.isSet("simulate") || parser.isSet("self-check");
    const QString directory=parser.isSet("data-dir")?parser.value("data-dir"):QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)+(simulation?"/simulation":"");
    QDir().mkpath(directory);QLockFile lock(directory+"/pilotage.lock");lock.setStaleLockTime(0);
    if(!lock.tryLock(0)) {qCritical()<<"Une autre instance utilise déjà ce dossier de données :"<<directory;return 2;}
    QQuickStyle::setStyle("Basic");
    Backend backend(directory,simulation);
    QQmlApplicationEngine qml;qml.rootContext()->setContextProperty("backend",&backend);
    QJsonArray qmlWarnings;
    QObject::connect(&qml,&QQmlEngine::warnings,&app,[&qmlWarnings](const QList<QQmlError> &errors){for(const auto &error:errors) qmlWarnings.append(error.toString());});
    qml.rootContext()->setContextProperty("launchFullscreen",parser.isSet("fullscreen"));
    QObject::connect(&qml,&QQmlApplicationEngine::objectCreationFailed,&app,[]{QCoreApplication::exit(1);},Qt::QueuedConnection);
    qml.load(QUrl("qrc:/qml/Main.qml"));if(qml.rootObjects().isEmpty())return 1;
    if(parser.isSet("self-check")) QTimer::singleShot(1000,&app,[&]{
        const bool ok=backend.state()["storageOk"].toBool() && !backend.state()["connected"].toBool() && backend.simulator().startCount()==0 && qmlWarnings.isEmpty();
        QJsonObject report{{"qmlLoaded",true},{"storageWritable",backend.state()["storageOk"].toBool()},
            {"connected",backend.state()["connected"].toBool()},{"startCommands",backend.simulator().startCount()},
            {"width",qml.rootObjects().first()->property("width").toInt()},{"height",qml.rootObjects().first()->property("height").toInt()},
            {"qmlWarnings",qmlWarnings},{"success",ok}};
        QSaveFile file(directory+"/self-check.json");const bool opened=file.open(QIODevice::WriteOnly);
        const auto bytes=QJsonDocument(report).toJson();const bool saved=opened && file.write(bytes)==bytes.size() && file.commit();
        app.exit(ok && saved?0:1);
    });
    return app.exec();
}
