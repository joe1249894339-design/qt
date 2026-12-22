#include "monitor.h"
using namespace ui;
Monitor::Monitor(QString path,quint16 port):core(path,port){
    auto v=page(this,"门窗状态监测与家居安防告警系统",1000,660);
    status=header(v,"家居安防监测台","HOME GUARD     /     住宅 01     /     TCP  127.0.0.1 : "+QString::number(core.port()));
    auto control=row(v);
    control->addWidget(summary=label("","bold"));control->addStretch();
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
    nav->addWidget(title);nav->addStretch();nav->addWidget(logs);
    v->addWidget(stack,1);historyPage();stack->addWidget(log);
    connect(logs,&QPushButton::clicked,this,[this,title]{
        int i=1-stack->currentIndex();stack->setCurrentIndex(i);
        title->setText(i?"通信日志":"事件与告警");logs->setText(i?"返回事件列表":"通信日志");
    });
    connect(arm,&QPushButton::clicked,this,[this]{core.command(true);});
    connect(disarm,&QPushButton::clicked,this,[this]{core.command(false);});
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
    summary->setText(QString("节点在线  %1 / 3      待确认  %2").arg(online).arg(core.events.pending()));
}
