#include <QtTest>
#include "monitor.h"
#include "simulator.h"
class Checks:public QObject {
    Q_OBJECT
private slots:
    void framing(){
        wire::Lines decoder;
        auto a=wire::frame("state","D01",1,true);
        QList<QByteArray> rows;
        auto add=[&](auto raw){rows<<raw;};
        QVERIFY(decoder.feed(a.left(12),add));QVERIFY(rows.isEmpty());
        QVERIFY(decoder.feed(a.mid(12)+a,add));QCOMPARE(rows.size(),2);
        QVERIFY(wire::parse(rows.first())["value"].toBool());
        QVERIFY(!decoder.feed(QByteArray(4097,'a'),add));
        QVERIFY(wire::parse(wire::frame("state","UNKNOWN",1,true)).isEmpty());
    }
    void reopen(){
        QTemporaryDir tmp;QVERIFY(tmp.isValid());
        auto path=tmp.filePath("test.db");
        {Events e(path);QVERIFY(e.add("D01","入户门开启",true));}
        {Events e(path);QCOMPARE(e.pending(),1);QVERIFY(e.confirm(1));QVERIFY(!e.confirm(1));}
        Events e(path);QCOMPARE(e.pending(),0);
    }
    void walkthrough();
};
void Checks::walkthrough(){
    ui::theme();
    Monitor m(":memory:",0);
    Simulator s(m.core.port());
    m.show();s.show();
    QTRY_VERIFY(m.core.synced && m.core.nodes[2].online);
    QCOMPARE(m.model.rowCount(),4);
    qInfo()<<"T01 online=3, disarmed";
    s.flip[0]->click();QTRY_VERIFY(m.core.nodes[0].active);
    m.arm->click();QVERIFY(!m.core.pending);QVERIFY(!m.core.armed);
    QCOMPARE(m.core.events.pending(),0);
    qInfo()<<"T02 open door blocks arming; alarms=0";
    s.flip[0]->click();QTRY_VERIFY(!m.core.nodes[0].active);
    m.arm->click();QTRY_VERIFY(m.core.armed);QCOMPARE(m.core.pending,0);
    s.flip[1]->click();QTRY_COMPARE(m.core.events.pending(),1);
    qInfo()<<"T03 armed, W01 open; alarms=1";
    QTest::qWait(80);
    QVERIFY(m.grab().save("monitor.png"));QVERIFY(s.grab().save("sim.png"));
    s.repeat->click();s.bad->click();
    QTRY_VERIFY(m.log->toPlainText().contains("拒绝非法报文"));
    QTRY_VERIFY(m.log->toPlainText().contains("忽略重复"));
    QCOMPARE(m.core.events.pending(),1);
    qInfo()<<"T04 replay and invalid packet rejected";
    s.flip[1]->click();QTRY_VERIFY(!m.core.nodes[1].active);
    m.filter->setCurrentIndex(1);m.node->setCurrentIndex(2);
    QCOMPARE(m.model.rowCount(),1);
    m.table->selectRow(0);QVERIFY(m.ack->isEnabled());m.ack->click();
    QCOMPARE(m.core.events.pending(),0);m.filter->setCurrentIndex(2);
    m.search->setText("客厅窗");QCOMPARE(m.model.rowCount(),1);
    QVERIFY(m.grab().save("history.png"));
    qInfo()<<"T05 confirmed alarm found by W01 and keyword";
}
QTEST_MAIN(Checks)
#include "checks.moc"
