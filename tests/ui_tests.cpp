#include <QtTest>
#include <QTemporaryDir>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QQuickItem>
#include <QQuickStyle>
#include "backend.h"

class UiTests:public QObject {
    Q_OBJECT
private slots:
    void operatorFlow();
};
void UiTests::operatorFlow() {
    QTemporaryDir d;Backend backend(d.path(),true);QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("backend",&backend);engine.rootContext()->setContextProperty("launchFullscreen",false);
    QStringList warnings;connect(&engine,&QQmlEngine::warnings,this,[&](const QList<QQmlError>& errors){for(const auto &e:errors)warnings<<e.toString();});
    engine.load(QUrl("qrc:/qml/Main.qml"));QVERIFY2(!engine.rootObjects().isEmpty(),qPrintable(warnings.join('\n')));
    auto *window=qobject_cast<QQuickWindow*>(engine.rootObjects().first());QVERIFY(window);QCOMPARE(window->size(),QSize(1024,600));QTest::qWait(100);
    auto *input=window->findChild<QQuickItem*>("objectInput");QVERIFY(input);input->forceActiveFocus();
    for(char key:QByteArray("0000123")) QTest::keyClick(window,static_cast<Qt::Key>(key));
    QTest::keyClick(window,Qt::Key_Return);QCOMPARE(backend.state()["objectId"].toString(),QString("0000123"));QCOMPARE(backend.simulator().startCount(),0);
    backend.connectTester();QTRY_VERIFY(backend.state()["identified"].toBool());backend.checkState();QTRY_VERIFY(backend.state()["canStart"].toBool());
    auto *start=window->findChild<QQuickItem*>("startButton");QVERIFY(start);QVERIFY(start->isEnabled());
    QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,start->mapToScene(QPointF(start->width()/2,start->height()/2)).toPoint());QVERIFY(backend.state()["active"].toBool());
    auto *stop=window->findChild<QQuickItem*>("stopButton");QVERIFY(stop);QVERIFY(stop->isEnabled());
    QTest::qWait(1150); // A real scheduled sample is available for the history chart.
    for(int i=0;i<4;++i) {window->setProperty("pageIndex",i);QTest::qWait(70);QVERIFY(stop->isVisible());QVERIFY(stop->mapToScene(QPointF(0,0)).y()<600);}
    backend.stop();QTRY_VERIFY(!backend.state()["active"].toBool());
    QCOMPARE(backend.history().size(),1);
    backend.selectTest(backend.controller().currentTestId());
    const auto shotDir=qEnvironmentVariable("PILOTAGE_SCREENSHOTS");
    if(!shotDir.isEmpty()) {QDir().mkpath(shotDir);for(int i=0;i<4;++i){window->setProperty("pageIndex",i);QTest::qWait(120);QVERIFY(window->grabWindow().save(shotDir+QString("/page-%1.png").arg(i)));}}
    window->showFullScreen();QTest::qWait(100);QCOMPARE(window->visibility(),QWindow::FullScreen);window->showNormal();
    QVERIFY2(warnings.isEmpty(),qPrintable(warnings.join('\n')));
}
int main(int argc,char **argv) {
#ifdef Q_OS_WIN
    qputenv("QT_QPA_FONTDIR","C:/Windows/Fonts");
#endif
    QGuiApplication app(argc,argv);app.setFont(QFont("Segoe UI",10));QQuickStyle::setStyle("Basic");UiTests t;return QTest::qExec(&t,argc,argv);
}
#include "ui_tests.moc"
