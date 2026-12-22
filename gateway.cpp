#include "gateway.h"
Gateway::Gateway(quint16 p):port(p){
    connect(&socket,&QTcpSocket::connected,this,[this]{
        input.clear();serial=0;previous.clear();
        send(wire::frame("sync","GW",++serial,armed));
        for(int i=0;i<3;i++)report(i);
        emit changed();
    });
    connect(&socket,&QTcpSocket::disconnected,this,&Gateway::changed);
    connect(&socket,&QTcpSocket::readyRead,this,[this]{
        if(!input.feed(socket.readAll(),[this](auto raw){
            emit log("接收  "+QString::fromUtf8(raw));
            auto o=wire::parse(raw);
            if(o["type"].toString()!="arm")return;
            if(drop){drop=false;emit log("已丢弃本次命令，模拟超时");emit changed();return;}
            armed=o["value"].toBool();
            send(wire::frame("ack","GW",o["seq"].toInt(),armed));
            emit changed();
        }))socket.abort();
    });
    connect(&timer,&QTimer::timeout,this,[this]{
        if(!online()){if(automatic)start();return;}
        for(int i=0;i<3;i++)report(i,"beat");
    });
    timer.start(2000);
}
