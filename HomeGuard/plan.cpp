#include "simulator.h"
void Simulator::paintPlan(QPainter &p){
    p.setRenderHint(QPainter::Antialiasing);
    const QColor ink("#21475b"),green("#078475"),red("#cc3d36"),pale("#e6eff3");
    const bool armed=link.armed, d=link.active[0], w=link.active[1], pir=link.active[2];
    const bool alarm=armed&&link.online()&&(d||w||pir);
    auto box=[&](int x,int y,int a,int b,QColor c,int r=6){
        p.setPen(Qt::NoPen);p.setBrush(c);p.drawRoundedRect(QRect(x,y,a,b),r,r);
    };
    auto text=[&](int x,int y,int width,QString s,QColor c,int size=14){
        auto f=p.font();f.setPixelSize(size);f.setBold(true);p.setFont(f);p.setPen(c);
        p.drawText(QRect(x,y,width,25),Qt::AlignCenter,s);
    };
    auto line=[&](int x,int y,int u,int v,QColor c,int t=6){
        p.setPen(QPen(c,t,Qt::SolidLine,Qt::RoundCap));p.drawLine(x,y,u,v);
    };
    box(10,4,560,39,alarm?QColor("#ffe5e1"):pale,10);
    text(10,10,560,!link.online()?"网关未连接":alarm?"紧急告警   /   疑似入侵":
         scene==Retry?"已离家  /  尚未布防":scene==Leaving?"主人离家中":armed?"住宅已布防":"住宅已撤防",alarm?red:ink,17);
    box(69,91,440,214,QColor("#f3f7f8"));
    box(70,93,142,210,QColor("#e0edf2"));
    // 玄关感应区与客厅家具
    p.setPen(Qt::NoPen);p.setBrush(pir?QColor(244,112,76,67):QColor(6,159,139,29));
    p.drawEllipse(QPoint(159,200),83,72);
    box(280,207,181,76,QColor("#deeaeb"),16);
    box(320,212,82,25,QColor("#c2d6dc"));
    box(292,247,145,38,QColor("#88aabb"),9);
    for(int j=0;j<3;j++)box(302+j*42,244,39,30,QColor("#abc5cf"));
    box(466,118,22,114,ink);box(472,130,10,90,QColor("#608395"));
    text(238,120,83,"客厅",ink,16);text(87,104,100,"玄关",ink,16);
    line(69,91,326,91,ink);line(416,91,509,91,ink);line(509,91,509,305,ink);
    line(69,305,509,305,ink);line(69,91,69,159,ink);line(69,239,69,305,ink);
    line(212,91,212,137,ink);line(212,255,212,305,ink);
    line(69,159,d?142:69,d?159:239,d?red:green,5);
    if(w){line(326,91,348,113,red,4);line(416,91,394,113,red,4);}
    else line(326,91,416,91,green,5);
    text(94,54,193,w?"客厅窗  ·  已开启":"客厅窗  ·  已关闭",w?red:green);
    text(7,319,165,d?"入户门  ·  已开启":"入户门  ·  已关闭",d?red:green);
    text(180,319,205,pir?"玄关感应  ·  有人活动":"玄关感应  ·  静止",pir?red:green);
    text(385,319,187,alarm?"请在监测台确认":"住宅  01",alarm?red:ink);
    if(alarm){
        p.setPen(QPen(QColor(220,54,44,100+int(85*qSin(QDateTime::currentMSecsSinceEpoch()%1000*0.006283))),4));
        p.setBrush(Qt::NoBrush);p.drawRoundedRect(QRect(4,2,571,360),13,13);
    }
    auto person=[&](QPointF pt,QColor color,QString name){
        p.save();p.translate(pt);p.setPen(QPen(Qt::white,2));p.setBrush(color);
        p.drawEllipse(QPoint(),16,16);p.setPen(Qt::NoPen);p.setBrush(Qt::white);
        p.drawEllipse(QPoint(0,-5),4,4);p.drawRoundedRect(QRect(-7,1,14,8),4,4);
        text(-40,16,80,name,color,13);p.restore();
    };
    if(scene==Leaving)person({160-132*qMin(1.,step/18.),199},green,"主人");
    else if(route[0]>=0||route[1]>=0){
        if(route[0]>=0){
            const double t=route[0]/26.;
            person({28+90*t,199},red,"撬门");
        }
        if(route[1]>=0){
            const double t=route[1]/26.;
            person({371-177*qMax(0.,(t-.41)/.59),67+132*qMin(1.,t/.41)},QColor("#ac3729"),"翻窗");
        }
    }else if((alarm||scene==Held)&&pir)person({160,199},red,"疑似入侵");
    else if(!armed&&scene==Idle)person({266,189},green,"主人");
}
