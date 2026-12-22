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
    void mismatchedReply(){
        Station server(":memory:",0);
        QTcpSocket gw;
        gw.connectToHost(QHostAddress::LocalHost,server.port());
        QTRY_VERIFY(server.peer);
        gw.write(wire::frame("sync","GW",1,false));
        for(auto id:wire::ids)gw.write(wire::frame("state",id,2,false));
        QTRY_VERIFY(server.nodes[2].online);
        server.command(true);
        const auto seq=server.pending;
        QVERIFY(seq>0);
        gw.write(wire::frame("ack","GW",seq+1,true)+wire::frame("ack","GW",seq,false));
        gw.write(wire::frame("state","D01",3,false));
        QTRY_COMPARE(server.nodes[0].seq,3);
        QVERIFY(!server.armed);QCOMPARE(server.pending,seq);
        gw.write(wire::frame("ack","GW",seq,true));
        QTRY_VERIFY(server.armed);
        QCOMPARE(server.pending,0);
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
    m.filter->setCurrentIndex(0);m.node->setCurrentIndex(0);m.search->clear();
    s.flip[2]->click();QTRY_COMPARE(m.core.events.pending(),1);
    QTest::qWait(2300);QCOMPARE(m.core.events.pending(),1);
    s.flip[2]->click();QTRY_VERIFY(!m.core.nodes[2].active);
    qInfo()<<"T06 PIR active through heartbeat; one alarm";
    s.on[0]->click();
    QTRY_VERIFY_WITH_TIMEOUT(!m.core.nodes[0].online,8000);
    QVERIFY(m.core.nodes[1].online&&m.core.nodes[2].online);
    QCOMPARE(m.core.events.pending(),2);
    s.on[0]->click();QTRY_VERIFY(m.core.nodes[0].online);
    qInfo()<<"T07 D01 offline then online; W01 and P01 stayed online";
    m.disarm->click();QTRY_VERIFY(!m.core.armed);
    s.fault->click();m.arm->click();
    QTRY_VERIFY_WITH_TIMEOUT(m.log->toPlainText().contains("应答超时"),4500);
    QTRY_VERIFY(m.core.synced && m.core.nodes[2].online);
    QVERIFY(!m.core.armed);QCOMPARE(m.core.pending,0);
    qInfo()<<"T08 suppressed arm command timed out, resynced disarmed";
    s.power->click();QTRY_VERIFY(!m.core.synced && !m.core.nodes[1].online);
    s.power->click();QTRY_VERIFY(m.core.synced && m.core.nodes[2].online);
    QCOMPARE(m.core.events.pending(),2);
    qInfo()<<"T09 manual disconnect and reconnect; old alarms retained";
    QFile trace("tcp.txt");QVERIFY(trace.open(QIODevice::WriteOnly));
    trace.write(m.log->toPlainText().toUtf8());
}
QTEST_MAIN(Checks)
#include "checks.moc"
