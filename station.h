#pragma once
#include "events.h"
struct Sensor {
    int seq=0;
    bool online=false,active=false;
    qint64 last=0;
    QString stamp="—";
};
class Station:public QObject {
    Q_OBJECT
    QTcpServer server;
    QTimer tick,deadline;
    QElapsedTimer clock;
    wire::Lines lines;
    int serial=0,query=0;
    bool target=false;
    void accept();
    void receive(QByteArray raw);
    void check();
    void offline(int i);
public:
    Events events;
    QTcpSocket *peer=nullptr;
    Sensor nodes[3];
    bool synced=false,armed=false;
    int pending=0;
    QString notice="等待模拟器接入";
    explicit Station(QString path,quint16 port=wire::port);
    ~Station() override{
        // 先解除连接，防止 server 在 events 销毁后回调离线逻辑。
        if(peer){peer->disconnect(this);peer->abort();}
    }
    quint16 port()const{return server.serverPort();}
    void command(bool on);
    bool record(QString id,QString detail,bool alarm=false,QString key={},QString stamp={}){
        bool inserted=false;
        bool saved=events.add(id,detail,alarm,key,stamp,&inserted);
        if(!saved)notice="写入失败  "+events.error;
        if(inserted)emit history();
        if(alarm&&(inserted||!saved))emit alarmRaised(detail);
        return saved;
    }
signals:
    void log(QString message);
    void changed();
    void history();
    void alarmRaised(QString detail);
};
