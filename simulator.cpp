#include "simulator.h"
using namespace ui;
void Simulator::setupTools(QVBoxLayout *v){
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
                feedback.clear();link.active[i]=!link.active[i];link.report(i);refresh();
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
}
void Simulator::refresh(){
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
    bool online=link.online(),armed=link.armed;
    bool ready=online&&link.enabled[0]&&link.enabled[1]&&link.enabled[2];
    bool active=link.active[0]||link.active[1]||link.active[2];
    if(scene==Leaving&&armed){scene=Idle;step=0;}
    if(scene==Returning&&!armed){for(int i=0;i<3;i++)sensor(i,false);}
    if(!online || (scene==Waiting&&armed) || (scene==Returning&&!armed) ||
       ((scene==Door||scene==Window||scene==Motion)&&!armed)){
        scene=Idle;step=0;feedback.clear();
    }
    bool idle=scene==Idle;
    leave->setEnabled(idle&&ready&&!armed&&!active);
    home->setEnabled(idle&&online&&armed);
    stay->setEnabled(idle&&online);
    reset->setEnabled(scene!=Waiting&&scene!=Returning);
    for(auto b:{door,windowIn,motion})b->setEnabled(idle&&ready&&armed&&!active);
    for(int i=0;i<3;i++){flip[i]->setEnabled(idle);on[i]->setEnabled(idle);}
    QString line;
    if(!online)line="等待连接家居安防监测台";
    else if(scene==Leaving)line=step<20?"主人经过玄关，正在出门…":
        QString("入户门已关，%1 秒后自动布防   ·   可点复位取消").arg(5-(step-20)/10);
    else if(scene==Waiting)line="正在请求布防，请等待网关应答";
    else if(scene==Returning)line="验证通过，等待撤防应答";
    else if(!ready)line="部分传感器暂停上报，请在设备页恢复";
    else if(armed&&active)line=link.active[2]?"疑似入侵  /  玄关检测到人员活动":"疑似入侵  /  门窗异常开启";
    else if(!feedback.isEmpty())line=feedback;
    else if(active)line="在家模式  /  请先关闭门窗、恢复静止";
    else if(armed)line="离家布防中  /  选择一种入侵方式进行演示";
    else line="主人在家  /  点击「主人离家」开始演示";
    guide->setText(line);
    guide->setStyleSheet(armed&&active&&online?"font-weight:bold;color:#bd3737":"font-weight:bold;color:#096e68");
    plan->update();
}

class Plan final:public QWidget {
    Simulator *sim;
public:
    explicit Plan(Simulator *s):sim(s){setMinimumSize(470,310);}
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);
        qreal k=qMin(width()/580.,height()/370.);
        p.translate((width()-580*k)/2,(height()-370*k)/2);
        p.scale(k,k);sim->paintPlan(p);
    }
};

Simulator::Simulator(quint16 port,QString settings):link(port,settings){
    auto v=page(this,"门窗安防 · 设备模拟器",940,626);
    status=header(v,"住宅安防模拟器","住宅 01     /     V3     /     本机网关  "+QString::number(port)+"     /     心跳 2 秒");
    auto nav=row(v);auto scenes=button("场景演示"),tools=button("设备与报文");
    for(auto b:{scenes,tools}){b->setCheckable(true);nav->addWidget(b);}
    scenes->setChecked(true);nav->addStretch();nav->addWidget(guide=label(""));
    auto pages=new QStackedWidget;v->addWidget(pages,1);
    auto demo=new QWidget, devices=new QWidget;
    pages->addWidget(demo);pages->addWidget(devices);
    connect(scenes,&QPushButton::clicked,this,[pages]{pages->setCurrentIndex(0);});
    connect(tools,&QPushButton::clicked,this,[pages]{pages->setCurrentIndex(1);});
    auto group=new QButtonGroup(this);group->addButton(scenes);group->addButton(tools);
    auto layout=new QHBoxLayout(demo);layout->setContentsMargins(0,0,0,0);layout->setSpacing(14);
    auto map=new QFrame;map->setObjectName("box");layout->addWidget(map,1);
    auto mv=new QVBoxLayout(map);mv->setContentsMargins(12,10,12,10);
    mv->addWidget(plan=new Plan(this),1);
    auto hint=label("绿点为主人，红点为模拟入侵者。传感器只判断开关和活动。","hint");
    hint->setAlignment(Qt::AlignCenter);mv->addWidget(hint);
    auto side=new QFrame;side->setObjectName("box");side->setFixedWidth(236);layout->addWidget(side);
    auto sv=new QVBoxLayout(side);sv->setContentsMargins(16,14,16,14);sv->setSpacing(8);
    sv->addWidget(label("01   主人状态","bold"));
    sv->addWidget(leave=button("主人离家  ·  5 秒布防",true));
    auto pair=row(sv);pair->addWidget(stay=button("主人在家"));pair->addWidget(home=button("主人回家"));
    sv->addWidget(label("撤防演示 PIN   2468","hint"));sv->addStretch();
    sv->addWidget(label("02   入侵演示","bold"));
    sv->addWidget(door=button("小偷撬门入侵"));
    sv->addWidget(windowIn=button("小偷翻窗入侵"));
    sv->addWidget(motion=button("室内异常活动"));
    sv->addStretch();sv->addWidget(reset=button("场景复位"));
    sv->addWidget(label("复位保留布防状态和历史记录","hint"));
    auto dv=new QVBoxLayout(devices);dv->setContentsMargins(0,0,0,0);
    setupTools(dv);
    connect(leave,&QPushButton::clicked,this,[this]{startScene(Leaving);});
    connect(door,&QPushButton::clicked,this,[this]{startScene(Door);});
    connect(windowIn,&QPushButton::clicked,this,[this]{startScene(Window);});
    connect(motion,&QPushButton::clicked,this,[this]{startScene(Motion);});
    connect(reset,&QPushButton::clicked,this,&Simulator::clearScene);
    auto back=[this]{
        if(link.armed&&!owner(this))return;
        if(!link.online())return;
        if(link.armed)startScene(Returning);else clearScene();
    };
    connect(home,&QPushButton::clicked,this,back);
    connect(stay,&QPushButton::clicked,this,back);
    connect(&clock,&QTimer::timeout,this,&Simulator::advance);
    clock.setTimerType(Qt::PreciseTimer);clock.start(100);
    refresh();link.start();
}
void Simulator::sensor(int i,bool active){
    if(active==link.active[i])return;
    link.active[i]=active;link.report(i);
}
void Simulator::clearScene(){
    scene=Idle;step=0;feedback.clear();
    for(int i=0;i<3;i++)sensor(i,false);
    refresh();
}
void Simulator::startScene(Scene next){
    scene=next;step=0;feedback.clear();
    if(next==Returning)link.requestMode(false);
    if(next==Waiting)link.requestMode(true);
    if(next==Leaving){sensor(2,true);sensor(0,true);}
    if(next==Door||next==Window)sensor(next==Door?0:1,true);
    if(next==Motion)sensor(2,true);
    refresh();
}
void Simulator::advance(){
    if(scene==Idle){
        if(link.armed&&(link.active[0]||link.active[1]||link.active[2]))plan->update();
        return;
    }
    ++step;
    if(scene==Leaving){
        if(step==20){sensor(0,false);sensor(2,false);}
        if(step>=70)startScene(Waiting);
    }else if(scene==Waiting||scene==Returning){
        if(step>=45){scene=Idle;feedback="模式未切换，请检查监测台后重试";}
    }else{
        if(step==26)sensor(2,true);
        if(step>=32)scene=Idle;
    }
    refresh();
}
