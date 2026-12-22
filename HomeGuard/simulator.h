#pragma once
#include "gateway.h"
#include "style.h"
class Simulator:public QWidget {
public:
    Gateway link;
    QPushButton *power,*fault,*repeat,*bad,*flip[3];
    QCheckBox *on[3];
    QLabel *status,*state[3];
    explicit Simulator(quint16 port=wire::port,QString settings={}):link(port,settings){
        using namespace ui;
        auto v=page(this,"门窗安防 · 设备模拟器",820,570);
        status=header(v,"设备模拟器","SENSOR SIM     /     127.0.0.1 : "+QString::number(port)+"     /     心跳 2 秒");
        auto h=row(v);h->addWidget(label("传感节点","bold"));h->addStretch();
        h->addWidget(label("取消上报后，监测端将在 6 秒后标记离线","hint"));
        power=button("断开网关");h->addWidget(power);
        connect(power,&QPushButton::clicked,this,[this]{
            link.automatic=!link.automatic;
            if(link.automatic)link.start();else link.socket.abort();refresh();
        });
        auto panel=new QFrame;panel->setObjectName("box");v->addWidget(panel);
        auto grid=new QGridLayout(panel);grid->setContentsMargins(18,12,18,12);grid->setVerticalSpacing(10);
        for(int i=0;i<3;i++){
            grid->addWidget(label(wire::ids[i],"hint"),i,0);
            grid->addWidget(label(wire::names[i],"bold"),i,1);
            grid->addWidget(state[i]=label(""),i,2);
            grid->addWidget(on[i]=new QCheckBox("上报"),i,3);on[i]->setChecked(true);
            grid->addWidget(flip[i]=button("",true),i,4);
            connect(on[i],&QCheckBox::toggled,this,[this,i](bool checked){
                link.enabled[i]=checked;link.report(i);refresh();
            });
            connect(flip[i],&QPushButton::clicked,this,[this,i]{
                link.active[i]=!link.active[i];link.report(i);refresh();
            });
        }
        auto a=row(v);a->addWidget(label("异常模拟","bold"));a->addStretch();
        a->addWidget(repeat=button("重发上一帧"));
        a->addWidget(bad=button("发送非法帧"));
        a->addWidget(fault=button("丢弃下次命令"));fault->setCheckable(true);
        connect(repeat,&QPushButton::clicked,&link,&Gateway::replay);
        connect(bad,&QPushButton::clicked,this,[this]{link.send("{\"id\":\"D01\",\"type\":\"state\",\"value\":9}\n");});
        connect(fault,&QPushButton::clicked,this,[this](bool b){link.drop=b;});
        auto log=console();v->addWidget(log,1);
        connect(&link,&Gateway::log,log,&QPlainTextEdit::appendPlainText);
        connect(&link,&Gateway::changed,this,&Simulator::refresh);
        refresh();link.start();
    }
    void refresh(){
        status->setText(!link.online()?(link.automatic?"等待监测端":"已断开"):(link.armed?"在线   /   已布防":"在线   /   已撤防"));
        power->setText(link.automatic?"断开网关":"连接网关");
        fault->setChecked(link.drop);
        for(auto b:{fault,repeat,bad})b->setEnabled(link.online());
        for(int i=0;i<3;i++){
            bool x=link.active[i];
            state[i]->setText(i==2?(x?"有人活动":"静止"):(x?"已开启":"已关闭"));
            state[i]->setStyleSheet(x?"color:#ba4936":"color:#08796f");
            flip[i]->setText(i==2?(x?"恢复静止":"模拟活动"):(x?"关闭":"开启"));
        }
    }
};
