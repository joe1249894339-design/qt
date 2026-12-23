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
                feedback.clear();link.enabled[i]=checked;link.report(i);refresh();
            });
            connect(flip[i],&QPushButton::clicked,this,[this,i]{
                feedback.clear();sensor(i,!link.active[i]);refresh();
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
        if(link.temporaryMode)status->setText(status->text()+"  ·  仅本次有效");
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
    // 倒计时只负责申请布防。动画结束后保持现场，复位由用户触发。
    if(!online){
        if(scene==Leaving||scene==Waiting)scene=Retry;
        // 本地运动与网络连接独立，离线时继续经过玄关并保存触发。
        else if(scene==Idle||scene==Away||scene==Returning)scene=active&&scene==Returning?Held:armed?Away:Idle;
    }else if((scene==Waiting||scene==Leaving||scene==Retry)&&armed){
        scene=Away;feedback.clear();
        auto next=queued;queued=Idle;
        if(next!=Idle&&ready&&!active){startScene(next);return;}
    }else if(scene==Returning&&!armed){
        scene=active?Held:Idle;
    }else if(scene==Idle&&armed)scene=Away;
    else if(scene==Away&&!armed)scene=Idle;
    else if((scene==Door||scene==Window||scene==Both||scene==Motion)&&!armed)scene=Held;

    const bool departing=scene==Leaving||scene==Waiting;
    const bool moving=scene==Door||scene==Window||scene==Both||scene==Motion;
    const bool controls=scene==Idle||scene==Away||scene==Held||scene==Retry;
    leave->setText(scene==Retry?"重试布防":"主人离家  ·  5 秒布防");
    const bool selecting=departing||scene==Retry;
    for(auto b:{door,windowIn,both,motion}){
        bool picked=(b==door&&(queued==Door||queued==Both))||
                    (b==windowIn&&(queued==Window||queued==Both))||
                    (b==both&&queued==Both)||(b==motion&&queued==Motion);
        const bool busy=moving||scene==Held||active;
        const bool addDoor=b==door&&route[1]>=0&&route[0]<0&&!link.active[0];
        const bool addWindow=b==windowIn&&route[0]>=0&&route[1]<0&&!link.active[1];
        const bool available=(b==door&&link.enabled[0])||(b==windowIn&&link.enabled[1])||
                             (b==both&&link.enabled[0]&&link.enabled[1])||(b==motion&&link.enabled[2]);
        b->setEnabled((online||armed)&&available&&scene!=Returning&&
            (selecting||!busy||(armed&&(addDoor||addWindow))));
        b->setToolTip(!available?"对应传感器暂停上报":picked?"再点一次取消预选":"");
        b->setStyleSheet(picked?"background:#08796f;color:white;border-color:#08796f":"");
    }
    leave->setEnabled(online&&!armed&&!departing&&scene!=Returning);
    home->setEnabled(online&&(armed||scene==Leaving)&&scene!=Returning);
    stay->setEnabled(online&&scene!=Returning);
    reset->setEnabled(true);
    for(int i=0;i<3;i++){
        flip[i]->setEnabled(controls&&scene!=Held&&queued==Idle);
        flip[i]->setToolTip(scene==Held?"请先手动复位":"");
        on[i]->setEnabled(controls);
    }
    QString line;
    if(!online)line=armed?QString("网关离线  ·  仍在布防  ·  待补传 %1 条").arg(link.outstanding()):"等待监测台连接，状态变化将在重连后补传";
    else if(!feedback.isEmpty())line=feedback;
    else if(scene==Retry)line="主人已离家，尚未布防  ·  请点重试布防";
    else if(departing){
        line=scene==Waiting?"正在申请布防":step<20?"主人正在出门":
            QString("%1 秒后布防").arg(5-(step-20)/10);
        line+=queued==Idle?"  ·  可预选入侵方式":"  ·  已选"+QString(queued==Both?"撬门和翻窗":queued==Door?"撬门":queued==Window?"翻窗":"室内活动");
        if(queued!=Idle)line+="，再点取消";
    }else if(scene==Returning)line="正在申请撤防";
    else if(!ready)line="部分节点停报  ·  其他在线节点仍可独立演示";
    else if(armed&&route[0]>=0&&route[1]>=0)line="撬门与翻窗同时发生  ·  手动复位可清除现场";
    else if(armed&&(route[0]>=0||route[1]>=0))line=route[0]>=0?"撬门已触发  ·  可追加翻窗或手动复位":"翻窗已触发  ·  可追加撬门或手动复位";
    else if(moving)line="正在模拟入侵  ·  现场将保留至手动复位";
    else if(scene==Held||active)line=armed?"现场已保留  ·  点「手动复位」再试其他场景":"已撤防  ·  点「手动复位」清除现场";
    else if(armed)line="主人已离家  ·  请选择入侵方式或点击主人回家";
    else line="主人在家  ·  点击「主人离家」开始演示";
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
    status=header(v,"住宅安防模拟器","住宅 01     /     V3.5     /     本机网关  "+QString::number(port)+"     /     心跳 2 秒");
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
    auto sv=new QVBoxLayout(side);sv->setContentsMargins(16,14,16,14);sv->setSpacing(6);
    sv->addWidget(label("01   主人状态","bold"));
    sv->addWidget(leave=button("主人离家  ·  5 秒布防",true));
    auto pair=row(sv);pair->addWidget(stay=button("主人在家"));pair->addWidget(home=button("主人回家"));
    sv->addWidget(label("撤防演示 PIN   2468","hint"));sv->addStretch();
    sv->addWidget(label("02   入侵演示","bold"));
    sv->addWidget(both=button("撬门和翻窗同时发生",true));
    sv->addWidget(door=button("小偷撬门入侵"));
    sv->addWidget(windowIn=button("小偷翻窗入侵"));
    sv->addWidget(motion=button("室内异常活动"));
    sv->addStretch();sv->addWidget(reset=button("手动复位"));
    sv->addWidget(label("仅清除现场，保留模式与记录","hint"));
    auto dv=new QVBoxLayout(devices);dv->setContentsMargins(0,0,0,0);
    setupTools(dv);
    connect(&link,&Gateway::rejected,this,[this](QString reason){
        scene=link.armed?Away:Retry;feedback=reason;refresh();
    });
    connect(leave,&QPushButton::clicked,this,[this]{
        if(scene==Held||link.active[0]||link.active[1]||link.active[2]){
            feedback="请先手动复位，再模拟离家";refresh();return;
        }
        if(link.enabled[0]&&link.enabled[1]&&link.enabled[2])startScene(scene==Retry?Waiting:Leaving);
        else{feedback="请先在设备页恢复三个节点的上报";refresh();}
    });
    connect(both,&QPushButton::clicked,this,[this]{choose(Both);});
    connect(door,&QPushButton::clicked,this,[this]{choose(Door);});
    connect(windowIn,&QPushButton::clicked,this,[this]{choose(Window);});
    connect(motion,&QPushButton::clicked,this,[this]{choose(Motion);});
    connect(reset,&QPushButton::clicked,this,&Simulator::clearScene);
    auto back=[this]{
        if(scene==Waiting){feedback="布防请求已发出，请等应答后再回家";refresh();return;}
        if(scene==Leaving||scene==Retry){clearScene();return;}
        if(link.armed&&!owner(this))return;
        if(!link.online())return;
        if(link.armed)startScene(Returning);else{feedback=scene==Held?"已在家，清除现场请点手动复位":"当前已在家";refresh();}
    };
    connect(home,&QPushButton::clicked,this,back);
    connect(stay,&QPushButton::clicked,this,back);
    connect(&clock,&QTimer::timeout,this,&Simulator::advance);
    clock.setTimerType(Qt::PreciseTimer);clock.start(100);
    refresh();link.start();
}
void Simulator::sensor(int i,bool active){
    if(active==link.active[i])return;
    link.change(i,active);
}
void Simulator::choose(Scene next){
    feedback.clear();
    if(scene==Leaving||scene==Waiting||scene==Retry){
        if(queued==next)queued=Idle;
        else if(queued==Both&&next==Door)queued=Window;
        else if(queued==Both&&next==Window)queued=Door;
        else if((queued==Window&&next==Door)||(queued==Door&&next==Window))queued=Both;
        else queued=next;
    }else if(scene==Returning)feedback="正在撤防，请等待应答";
    else if(!link.armed)feedback="请先点「主人离家」，倒计时内可选入侵方式";
    else if((next==Door&&link.enabled[0])||(next==Window&&link.enabled[1])||
            (next==Motion&&link.enabled[2])||(next==Both&&link.enabled[0]&&link.enabled[1])){
        startScene(next);return;
    }else feedback="请先恢复对应节点的上报";
    refresh();
}
void Simulator::clearScene(){
    route[0]=route[1]=-1;
    queued=Idle;feedback.clear();
    if(scene!=Waiting&&scene!=Returning){scene=link.armed?Away:Idle;step=0;}
    for(int i=0;i<3;i++)sensor(i,false);
    refresh();
}
void Simulator::startScene(Scene next){
    if(next==Door||next==Window||next==Both||next==Motion){
        const bool extra=(next==Door&&route[1]>=0&&route[0]<0)||
                         (next==Window&&route[0]>=0&&route[1]<0);
        if(!link.armed||scene==Returning)return;
        if(!extra&&(scene!=Away||link.active[0]||link.active[1]||link.active[2]))return;
        if(next==Door||next==Both){route[0]=0;sensor(0,true);}
        if(next==Window||next==Both){route[1]=0;sensor(1,true);}
        if(route[0]>=0&&route[1]>=0)next=Both;
    }
    scene=next;step=0;feedback.clear();
    if(next==Returning)link.requestMode(false);
    if(next==Waiting)link.requestMode(true);
    if(next==Leaving){sensor(2,true);sensor(0,true);}
    if(next==Motion)sensor(2,true);
    refresh();
}
void Simulator::advance(){
    if(scene==Idle||scene==Away||scene==Held||scene==Retry){
        if(link.armed&&(link.active[0]||link.active[1]||link.active[2]))plan->update();
        return;
    }
    ++step;
    if(scene==Leaving){
        if(step==20){sensor(0,false);sensor(2,false);}
        if(step>=70)startScene(Waiting);
    }else if(scene==Waiting||scene==Returning){
        if(step>=45){
            scene=link.armed?Away:Retry;
            feedback=link.armed?"撤防失败，请再点主人回家":"主人已离家，未收到布防确认  ·  请点重试布防";
        }
    }else{
        bool moving=false;
        for(int &t:route){
            if(t<0||t>=26)continue;
            if(++t==26)sensor(2,true); // 共用同一只玄关传感器，只上报一次触发沿
            else moving=true;
        }
        if(!moving)scene=Held;
    }
    refresh();
}
