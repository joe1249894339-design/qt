#include <QtTest>
#include "monitor.h"
#include "trend.h"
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
    void scenarios(){
        Monitor m(":memory:",0);Simulator s(m.core.port());
        m.show();s.show();QTRY_VERIFY(m.core.nodes[2].online);
        QVERIFY(s.door->isEnabled());QVERIFY(s.grab().save("home.png"));
        s.leave->click();QTRY_VERIFY(m.core.nodes[0].active);
        s.reset->click();QTRY_VERIFY(!m.core.nodes[0].active);
        QCOMPARE(s.scene,Simulator::Idle);QVERIFY(!m.core.armed);
        s.leave->click();QTRY_VERIFY(s.step>=22);
        QVERIFY(!m.core.armed);QVERIFY(s.grab().save("leaving.png"));
        QTRY_VERIFY_WITH_TIMEOUT(m.core.armed,7000);
        QCOMPARE(m.core.events.pending(),0);qInfo()<<"T16 exit, cancel, countdown and arm without false alarm";
        int n=0;
        for(int i=0;i<2;i++){
            auto b=i?s.windowIn:s.door;
            QVERIFY(b->isEnabled());b->click();QTRY_COMPARE(m.core.events.pending(),n+1);
            QVERIFY(m.core.nodes[i].active&&!m.core.nodes[2].active);
            QTest::qWait(850);QVERIFY(s.grab().save(i?"climb.png":"door.png"));
            QTRY_COMPARE(m.core.events.pending(),n+2);n+=2;
            QVERIFY(m.core.nodes[2].active&&m.pulse.isActive()&&m.alert->isVisible());
            QVERIFY(m.message->text().contains(wire::names[i]));
            QVERIFY(m.message->text().contains("玄关"));
            if(i){QVERIFY(s.grab().save("intrusion.png"));QVERIFY(m.alert->grab().save("warning.png"));}
            m.alert->findChild<QPushButton*>()->click();
            QVERIFY(!m.pulse.isActive());s.reset->click();
            QTRY_VERIFY(!m.core.nodes[i].active&&!m.core.nodes[2].active);
            QCOMPARE(m.core.events.pending(),n);QVERIFY(m.core.armed);
        }
        qInfo()<<"T17 door and T18 window each precede motion; reset preserves records";
        s.motion->click();QTRY_COMPARE(m.core.events.pending(),5);
        QVERIFY(!m.core.nodes[0].active&&!m.core.nodes[1].active);
        qInfo()<<"T19 motion with both entrances closed";
        QTimer::singleShot(50,[]{
            auto pin=qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
            if(pin){pin->setTextValue("0000");pin->accept();}
            QTimer::singleShot(50,[]{if(auto w=QApplication::activeModalWidget())w->close();});
        });
        s.home->click();QVERIFY(m.core.armed&&s.link.armed);
        QTimer::singleShot(50,[]{
            auto pin=qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
            if(pin){pin->setTextValue("2468");pin->accept();}
        });
        s.home->click();QTRY_VERIFY(!m.core.armed&&!s.link.armed);
        QVERIFY(s.link.active[2]);s.reset->click();QVERIFY(!s.link.active[2]);
        QCOMPARE(m.core.events.pending(),5);
        for(int i=0;i<5;i++){m.table->selectRow(0);m.ack->click();}
        QCOMPARE(m.core.events.pending(),0);QVERIFY(!m.alert->isVisible()&&!m.pulse.isActive());
        qInfo()<<"T20 wrong PIN blocked; correct PIN disarms; confirmation clears alert";
    }
    void manualReset(){
        Monitor m(":memory:",0);Simulator s(m.core.port());m.show();s.show();
        QTRY_VERIFY(m.core.nodes[2].online);
        QTest::mouseClick(s.leave,Qt::LeftButton);
        QTRY_COMPARE(s.scene,Simulator::Leaving);
        QTest::mouseClick(s.door,Qt::LeftButton);
        QCOMPARE(s.queued,Simulator::Door);
        QVERIFY(s.windowIn->isEnabled());
        QTest::mouseClick(s.windowIn,Qt::LeftButton);
        QCOMPARE(s.queued,Simulator::Both);
        s.door->click();
        QCOMPARE(s.queued,Simulator::Window);
        QTRY_VERIFY_WITH_TIMEOUT(m.core.armed,9000);
        QTRY_COMPARE(m.core.events.pending(),2);
        QTest::qWait(5300);
        QCOMPARE(s.scene,Simulator::Held);
        QVERIFY(s.link.armed&&s.link.active[1]&&s.link.active[2]);
        QVERIFY(s.home->isEnabled()&&s.reset->isEnabled());
        QVERIFY(s.grab().save("held.png"));
        QVERIFY(s.door->isEnabled());
        QVERIFY(!s.windowIn->isEnabled());
        QTest::mouseClick(s.reset,Qt::LeftButton);
        QTRY_VERIFY(!m.core.nodes[1].active&&!m.core.nodes[2].active);
        QCOMPARE(s.scene,Simulator::Away);
        QCOMPARE(m.core.events.pending(),2);
        QVERIFY(s.grab().save("away.png"));
        QTest::mouseClick(s.door,Qt::LeftButton);
        QTRY_COMPARE(m.core.events.pending(),3);
        QTest::mouseClick(s.reset,Qt::LeftButton);
        QTest::qWait(3000);
        QCOMPARE(m.core.events.pending(),3);
        QVERIFY(m.core.armed&&!m.core.nodes[2].active);
        qInfo()<<"T21 queued intrusion, held across heartbeats, manual reset, second intrusion";
    }
    void storageAndRetry(){
        QTemporaryDir dir;QVERIFY(dir.isValid());
        Monitor m(":memory:",0);
        // A directory in place of an INI file must fail even for an administrator.
        Simulator s(m.core.port(),dir.path());
        QTRY_VERIFY(m.core.nodes[2].online);
        s.fault->click();s.leave->click();s.motion->click();
        QTRY_VERIFY_WITH_TIMEOUT(s.scene==Simulator::Retry,14000);
        QVERIFY(!m.core.armed&&s.queued==Simulator::Motion);
        s.motion->click();s.windowIn->click();s.leave->click();
        QTRY_VERIFY(m.core.armed&&s.link.armed&&s.link.temporaryMode);
        QTRY_COMPARE(m.core.events.pending(),2);
        QVERIFY(s.scene==Simulator::Held&&s.link.active[1]&&s.link.active[2]);
        s.reset->click();QVERIFY(m.core.armed);
        m.core.command(false);QTRY_VERIFY(!s.link.armed&&!m.core.armed);
        qInfo()<<"T22 timeout keeps selection and T23 unwritable config still arms and disarms";
    }
    void simultaneousEntry(){
        Monitor m(":memory:",0);Simulator s(m.core.port());
        m.show();s.show();QTRY_VERIFY(m.core.nodes[2].online);
        m.arm->click();QTRY_VERIFY(m.core.armed);
        int alarms=0;
        for(int i:{0,1,2}){
            if(i==0)s.both->click();
            else{
                auto first=i==1?s.door:s.windowIn;
                auto other=i==1?s.windowIn:s.door;
                first->click();QTRY_VERIFY(s.route[i-1]>=6);
                int before=s.route[i-1];QVERIFY(other->isEnabled());other->click();
                QCOMPARE(s.route[i-1],before);QCOMPARE(s.route[2-i],0);
            }
            QTRY_VERIFY(m.core.nodes[0].active&&m.core.nodes[1].active);
            QCOMPARE(m.core.events.pending(),alarms+2);
            if(!i){
                QCOMPARE(s.route[0],s.route[1]);QTRY_VERIFY(s.route[0]>=14);
                QVERIFY(s.grab().save("both.png"));
            }
            QTRY_COMPARE(s.scene,Simulator::Held);
            alarms+=3;QTRY_COMPARE(m.core.events.pending(),alarms);
            for(const auto &name:wire::names)QVERIFY(m.message->text().contains(name));
            if(!i)QVERIFY(m.alert->grab().save("combined.png"));
            s.reset->click();QTRY_VERIFY(!m.core.nodes[0].active&&!m.core.nodes[1].active&&!m.core.nodes[2].active);
            QVERIFY(s.both->isEnabled()&&m.core.armed);
        }
        s.flip[0]->click();s.flip[1]->click();
        QTRY_VERIFY(m.core.nodes[0].active&&m.core.nodes[1].active);
        QCOMPARE(m.core.events.pending(),11);
        QVERIFY(!m.message->text().contains("玄关"));
        s.reset->click();s.both->click();s.reset->click();
        QTest::qWait(2900);QCOMPARE(m.core.events.pending(),13);
        QVERIFY(!m.core.nodes[2].active);
        qInfo()<<"T24 simultaneous and staggered routes; T25 both manual sensors, shared PIR and reset";
    }
    void reconnectAndSilence(){
        Monitor m(":memory:",0);Simulator s(m.core.port());
        QTRY_VERIFY(m.core.nodes[2].online);m.arm->click();QTRY_VERIFY(m.core.armed);
        s.both->click();QTRY_COMPARE(m.core.events.pending(true),3);
        QTRY_COMPARE(s.link.outstanding(),0);
        s.power->click();QTRY_VERIFY(!m.core.synced);
        s.power->click();QTRY_VERIFY(m.core.nodes[2].online);
        QCOMPARE(m.core.events.pending(true),3);QCOMPARE(m.core.events.pending(),4);
        m.filter->setCurrentIndex(4);QCOMPARE(m.model.rowCount(),3);
        for(int i=0;i<3;i++){m.table->selectRow(i);m.ack->click();}
        QCOMPARE(m.core.events.pending(true),0);QCOMPARE(m.core.events.pending(),1);
        QVERIFY(!m.pulse.isActive()&&!m.alert->isVisible()&&m.lamp->text().contains("亮"));
        qInfo()<<"T26 reconnect: 3 urgent + 1 offline; T27 no repeat tone after urgent confirmations";
    }
    void storeAndForward(){
        QTemporaryDir tmp;QVERIFY(tmp.isValid());
        auto cfg=tmp.filePath("gw.ini"),db=tmp.filePath("history.db");
        {
            Monitor m(db,0);Simulator s(m.core.port(),cfg);
            QTRY_VERIFY(m.core.nodes[2].online);m.arm->click();QTRY_VERIFY(m.core.armed);
            s.power->click();QTRY_VERIFY(!m.core.synced);
            s.flip[1]->click();s.flip[1]->click();s.flip[0]->click();
            QCOMPARE(s.link.outstanding(),3);
        }
        {
            Monitor m(db,0);Simulator s(m.core.port(),cfg);
            QTRY_VERIFY(m.core.nodes[2].online);QTRY_COMPARE(s.link.outstanding(),0);
            QVERIFY(m.core.armed&&m.core.nodes[0].active&&!m.core.nodes[1].active);
            QCOMPARE(m.core.events.pending(true),2);
            m.search->setText("补传");QCOMPARE(m.model.rowCount(),3);
            m.node->setCurrentIndex(2);QCOMPARE(m.model.rowCount(),2);
            QVERIFY(m.model.index(0,3).data().toString().contains("关闭"));
            QVERIFY(m.model.index(1,3).data().toString().contains("开启"));
            s.flip[0]->click();s.flip[1]->click();QTRY_COMPARE(m.core.events.pending(true),3);
            QTRY_COMPARE(s.link.outstanding(),0);
        }
        {
            Monitor m(db,0);Simulator s(m.core.port(),cfg);
            QTRY_VERIFY(m.core.nodes[2].online);
            QVERIFY(m.core.armed&&!m.core.nodes[0].active&&m.core.nodes[1].active);
            QCOMPARE(m.core.events.pending(true),3);
            s.reset->click();QTRY_VERIFY(!m.core.nodes[1].active);
        }
        qInfo()<<"T28 offline open/close delivered across restarts; T29 restored live window once";
    }
    void independentSensors(){
        Monitor m(":memory:",0);Simulator s(m.core.port());
        QTRY_VERIFY(m.core.nodes[2].online);m.arm->click();QTRY_VERIFY(m.core.armed);
        s.on[0]->click();QTRY_VERIFY_WITH_TIMEOUT(!m.core.nodes[0].online,8000);
        QVERIFY(!s.door->isEnabled()&&s.windowIn->isEnabled());
        s.windowIn->click();QTRY_VERIFY(m.core.nodes[1].active);
        QTRY_COMPARE(m.core.events.pending(true),2);
        s.reset->click();s.on[0]->click();s.on[1]->click();s.on[2]->click();
        QVERIFY(s.door->isEnabled()&&!s.windowIn->isEnabled()&&!s.motion->isEnabled());
        s.door->click();QTRY_VERIFY(m.core.nodes[0].active);
        QTRY_COMPARE(s.scene,Simulator::Held);
        QCOMPARE(m.core.events.pending(true),3);
        qInfo()<<"T30 independent D01/W01/P01 during partial outages";
    }
    void interruptedRoute(){
        Monitor m(":memory:",0);Simulator s(m.core.port());
        QTRY_VERIFY(m.core.nodes[2].online);m.arm->click();QTRY_VERIFY(m.core.armed);
        s.door->click();QTRY_VERIFY(s.route[0]>=4);
        s.power->click();QTRY_VERIFY(!m.core.synced);
        QTRY_COMPARE(s.scene,Simulator::Held);
        QCOMPARE(s.route[0],26);QVERIFY(s.link.active[2]);
        s.power->click();QTRY_VERIFY(m.core.nodes[2].active);
        QCOMPARE(m.core.events.pending(true),2);
        QTRY_COMPARE(s.link.outstanding(),0);s.reset->click();
        QTRY_VERIFY(!m.core.nodes[0].active&&!m.core.nodes[2].active);
        qInfo()<<"T31 offline route completed and PIR delivered once";
    }
    void transition(){
        Monitor m(":memory:",0);Simulator s(m.core.port());
        QTRY_VERIFY(m.core.nodes[2].online);
        m.arm->click();s.flip[1]->click();
        QTRY_VERIFY(!m.core.pending&&m.core.nodes[1].active);
        QVERIFY(!m.core.armed&&!s.link.armed);
        QVERIFY(m.core.notice.contains("拒绝"));
        qInfo()<<"T10 rejected arm with concurrent window opening";
        s.flip[1]->click();QTRY_VERIFY(!m.core.nodes[1].active);
        m.arm->click();QTRY_VERIFY(m.core.armed);
        s.fault->click();m.core.command(false);
        QTRY_VERIFY_WITH_TIMEOUT(m.core.notice.contains("核对实际"),5500);
        QVERIFY(m.core.armed&&m.core.synced);
        QCOMPARE(m.core.events.pending(),0);
        for(auto &n:m.core.nodes)QVERIFY(n.online);
        qInfo()<<"T11 disarm timed out, mode read back, no offline alarms";
    }
    void restart(){
        QTemporaryDir dir;QVERIFY(dir.isValid());QString file=dir.filePath("test.ini");
        Monitor m(":memory:",0);
        {
            Simulator s(m.core.port(),file);QTRY_VERIFY(m.core.nodes[2].online);
            m.arm->click();QTRY_VERIFY(m.core.armed);
        }
        QTRY_VERIFY(!m.core.peer);QCOMPARE(m.core.events.pending(),1);
        {
            Simulator s(m.core.port(),file);QTRY_VERIFY(m.core.nodes[2].online);
            QVERIFY(m.core.armed&&s.link.armed);s.flip[1]->click();
            QTRY_COMPARE(m.core.events.pending(),2);
            m.core.command(false);QTRY_VERIFY(!m.core.armed);
        }
        QTRY_VERIFY(!m.core.peer);
        Simulator fresh(m.core.port(),file);QTRY_VERIFY(m.core.synced);
        QVERIFY(!m.core.armed);
        qInfo()<<"T12 gateway restart restored both armed and disarmed modes";
    }
    void selectionAndCsv(){
        Monitor m(":memory:",0);Simulator s(m.core.port());QTRY_VERIFY(m.core.nodes[2].online);
        m.arm->click();QTRY_VERIFY(m.core.armed);
        s.flip[1]->click();QTRY_COMPARE(m.core.events.pending(),1);
        m.table->selectRow(0);auto id=m.model.index(0,0).data();
        s.flip[1]->click();QTRY_VERIFY(!m.core.nodes[1].active);
        QVERIFY(m.ack->isEnabled());
        QCOMPARE(m.model.index(m.table->currentIndex().row(),0).data(),id);
        m.ack->click();QCOMPARE(m.core.events.pending(),0);
        QCOMPARE(m.today,1);QVERIFY(m.lamp->text().contains("灭"));
        qInfo()<<"T13 selection preserved and correct alarm confirmed";
        m.filter->setCurrentIndex(4);QCOMPARE(m.model.rowCount(),1);
        QTemporaryDir dir;QFile file(dir.filePath("export.csv"));
        QVERIFY(m.exportCsv(file.fileName()));QVERIFY(file.open(QIODevice::ReadOnly));
        auto csv=QString::fromUtf8(file.readAll());
        QVERIFY(csv.contains("已确认")&&csv.contains("紧急")&&csv.contains("W01"));
        QCOMPARE(csv.count(QChar(10)),2);
        qInfo()<<"T14 filtered CSV header plus one urgent confirmed event";
    }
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
    m.stats->click();
    auto chart=static_cast<Trend*>(m.stack->currentWidget());
    QCOMPARE(chart->count[6][0],2);QCOMPARE(chart->count[6][1],1);
    QCOMPARE(m.today,3);QVERIFY(m.lamp->text().contains("亮"));
    QVERIFY(m.grab().save("trend.png"));m.stats->click();
    qInfo()<<"T15 trend totals: urgent=2 offline=1, pending lamp on";
    m.core.command(false);QTRY_VERIFY(!m.core.armed);
    s.fault->click();m.arm->click();
    QTRY_VERIFY_WITH_TIMEOUT(m.log->toPlainText().contains("应答超时"),4500);
    QTRY_VERIFY(m.core.synced && m.core.nodes[2].online && m.core.notice.contains("核对实际"));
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
