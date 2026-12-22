#pragma once
#include <QtWidgets>
#include <QtSql>
class Trend:public QWidget {
public:
    int count[7][2]={};
    QDate end;
    Trend(){setMinimumHeight(220);}
    void load(QSqlDatabase db){
        end=QDate::currentDate();
        for(auto &pair:count)pair[0]=pair[1]=0;
        QSqlQuery q(db);
        q.prepare("SELECT substr(stamp,1,10), detail LIKE '%离线', count(*) "
                  "FROM events WHERE alarm=1 AND stamp>=? GROUP BY 1,2");
        q.addBindValue(end.addDays(-6).toString(Qt::ISODate));
        if(q.exec())while(q.next()){
            int i=6-QDate::fromString(q.value(0).toString(),Qt::ISODate).daysTo(end);
            if(i>=0&&i<7)count[i][q.value(1).toInt()]=q.value(2).toInt();
        }
        update();
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(),Qt::white);
        QColor colors[]={QColor("#c24430"),QColor("#ae710a")};
        int peak=1;
        for(auto &v:count)peak=qMax(peak,v[0]+v[1]);
        p.setPen(QColor("#18364a"));p.drawText(20,28,"最近七天 · 全部告警（条）");
        for(int j=0;j<2;j++){
            int x=width()-235+110*j;
            p.fillRect(x,16,12,12,colors[j]);p.drawText(x+20,27,j?"离线提醒":"紧急告警");
        }
        int y=height()-40;
        p.setPen(QColor("#dce6ea"));p.drawLine(16,y,width()-16,y);
        for(int i=0;i<7;i++){
            int x=(2*i+1)*width()/14,total=count[i][0]+count[i][1];
            int h=total*(y-70)/peak,b=count[i][0]*(y-70)/peak;
            p.fillRect(x-22,y-b,44,b,colors[0]);p.fillRect(x-22,y-h,44,h-b,colors[1]);
            p.setPen(QColor("#18364a"));
            p.drawText(QRect(x-40,y-h-25,80,22),Qt::AlignCenter,QString::number(total));
            p.drawText(QRect(x-40,y+6,80,24),Qt::AlignCenter,i==6?"今天":end.addDays(i-6).toString("MM/dd"));
        }
    }
};
