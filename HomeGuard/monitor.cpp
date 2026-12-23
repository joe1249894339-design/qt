#include "monitor.h"
#include "trend.h"
using namespace ui;
Monitor::Monitor(QString path,quint16 port):core(path,port){
    auto v=page(this,"门窗状态监测与家居安防告警系统",1060,705);
    status=header(v,"家居安防监测台","HOME GUARD     /     住宅 01     /     V3.5     /     TCP  127.0.0.1 : "+QString::number(core.port()));
    auto control=row(v);
    control->addWidget(summary=label("","bold"));control->addStretch();
    control->addWidget(lamp);
    sound->setChecked(QCoreApplication::applicationName()=="HomeGuard"&&!qApp->arguments().contains("--verify"));
    control->addWidget(sound);
    connect(&core,&Station::alarmRaised,this,&Monitor::warn);
    connect(&pulse,&QTimer::timeout,this,[this]{
        if(sound->isChecked())QApplication::beep();
        lamp->setStyleSheet(lamp->styleSheet().contains("#b91c1c")?
            "color:#ba520c;font-weight:bold":"color:#b91c1c;background:#ffe1dc;font-weight:bold");
    });
    control->addWidget(note=label("","hint"));
    control->addWidget(arm);control->addWidget(disarm);
    auto cards=row(v);
    for(int i=0;i<3;i++){
        auto box=new QFrame;box->setObjectName("box");cards->addWidget(box,1);
        auto col=new QVBoxLayout(box);col->setContentsMargins(17,12,17,12);
        auto top=row(col);top->addWidget(label(wire::names[i],"bold"));top->addStretch();
        top->addWidget(label(wire::ids[i],"hint"));col->addWidget(values[i]=label("","value"));
        col->addWidget(times[i]=label("","hint"));
    }
    auto nav=row(v);auto title=label("事件与告警","bold");
    nav->addWidget(title);nav->addStretch();nav->addWidget(stats);nav->addWidget(logs);
    v->addWidget(stack,1);historyPage();stack->addWidget(log);
    auto chart=new Trend;stack->addWidget(chart);
    auto showPage=[this,title,chart](int page){
        int i=stack->currentIndex()==page?0:page;
        if(i==2)chart->load(core.events.db);
        stack->setCurrentIndex(i);
        title->setText(i==1?"通信日志":i==2?"告警统计":"事件与告警");
        logs->setText(i==1?"返回列表":"通信日志");stats->setText(i==2?"返回列表":"七日统计");
    };
    connect(logs,&QPushButton::clicked,this,[showPage]{showPage(1);});
    connect(stats,&QPushButton::clicked,this,[showPage]{showPage(2);});
    auto dayTimer=new QTimer(this);
    connect(dayTimer,&QTimer::timeout,this,[this]{counts();refresh();});dayTimer->start(60000);
    connect(arm,&QPushButton::clicked,this,[this]{core.command(true);});
    connect(disarm,&QPushButton::clicked,this,[this]{if(ui::owner(this))core.command(false);});
    connect(&core,&Station::log,log,&QPlainTextEdit::appendPlainText);
    connect(&core,&Station::changed,this,&Monitor::refresh);
    connect(&core,&Station::history,this,&Monitor::reload);
    reload();refresh();
}
void Monitor::refresh(){
    status->setText(!core.synced?"未同步":core.armed?"已布防":"已撤防");
    note->setText(core.events.error.isEmpty()?core.notice:core.events.error);
    arm->setEnabled(core.synced&&!core.pending&&!core.armed);
    disarm->setEnabled(core.synced&&!core.pending&&core.armed);
    int online=0;
    for(int i=0;i<3;i++){
        auto &n=core.nodes[i];online+=n.online;
        values[i]->setText(!n.online?"离线":i==2?(n.active?"有人活动":"静止"):(n.active?"已开启":"已关闭"));
        values[i]->setStyleSheet(!n.online?"color:#647789":n.active?"color:#c24430":"color:#08796f");
        times[i]->setText(QString(n.online?"在线    最近上报  ":"未连接    最后上报  ")+n.stamp);
    }
    // 所有节点恢复后，下一次弹窗从新一轮触发开始，历史和待确认数不变。
    if(!core.nodes[0].active&&!core.nodes[1].active&&!core.nodes[2].active)triggers.clear();
    int pending=core.events.pending();
    if(pulse.isActive()&&core.events.pending(true)==0){pulse.stop();alert->hide();triggers.clear();}
    lamp->setText(pending>0?"●  模拟灯亮":pending==0?"○  模拟灯灭":"灯状态未知");
    lamp->setStyleSheet(pending>0?"color:#bb520c;font-weight:bold":"color:#617888");
    summary->setText(QString("在线  %1 / 3    今日告警  %2    待确认  %3").arg(online)
        .arg(today<0?"—":QString::number(today)).arg(pending<0?"—":QString::number(pending)));
}
void Monitor::counts(){
    QSqlQuery q(core.events.db);
    q.prepare("SELECT COUNT(*) FROM events WHERE alarm=1 AND substr(stamp,1,10)=?");
    q.addBindValue(QDate::currentDate().toString(Qt::ISODate));
    today=q.exec()&&q.next()?q.value(0).toInt():-1;
    if(stack->currentIndex()==2)static_cast<Trend*>(stack->widget(2))->load(core.events.db);
}

void Monitor::warn(QString detail){
    if(sound->isChecked())QApplication::beep();
    if(detail.contains("离线")||qApp->arguments().contains("--verify"))return;
    if(!alert){
        alert=new QDialog(this,Qt::Dialog|Qt::WindowStaysOnTopHint);
        alert->setWindowTitle("住宅 01 · 紧急告警");
        alert->setAttribute(Qt::WA_ShowWithoutActivating);
        auto v=new QVBoxLayout(alert);v->setContentsMargins(22,18,22,18);
        auto title=label("疑似入侵，请核查现场");
        title->setStyleSheet("color:#bc3434;font-size:21px;font-weight:bold");
        v->addWidget(title);v->addWidget(message=label(""));
        v->addWidget(label("消音后仍需在事件列表中确认告警。","hint"));
        auto mute=button("消音并查看待确认记录",true);v->addWidget(mute);
        connect(mute,&QPushButton::clicked,this,[this]{
            alert->close();
            if(stack->currentIndex()==1)logs->click();
            if(stack->currentIndex()==2)stats->click();
            search->clear();node->setCurrentIndex(0);filter->setCurrentIndex(1);
            if(model.rowCount())table->selectRow(0);
            showNormal();raise();activateWindow();
        });
        connect(alert,&QDialog::finished,this,[this]{pulse.stop();triggers.clear();refresh();});
    }
    triggers<<QTime::currentTime().toString("HH:mm:ss   ")+detail;
    while(triggers.size()>3)triggers.removeFirst();
    message->setText(triggers.join('\n'));
    alert->adjustSize();
    if(!alert->isVisible()){
        auto rect=screen()->availableGeometry();
        alert->move(rect.left()+20,rect.bottom()-alert->height()-48);
        alert->show();
    }
    pulse.start(1200);
}
