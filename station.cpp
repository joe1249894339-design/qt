#include "station.h"

Station::Station(QString path,quint16 port):events(path){
    clock.start();
    connect(&server,&QTcpServer::newConnection,this,&Station::accept);
    if(!server.listen(QHostAddress::LocalHost,port))
        notice="监听失败  "+server.errorString();
    connect(&tick,&QTimer::timeout,this,&Station::check);
    tick.start(250);
}
void Station::accept(){
    auto s=server.nextPendingConnection();
    if(peer){s->abort();s->deleteLater();return;}
    peer=s;
    lines.clear();
    for(auto &n:nodes)n=Sensor{};
    notice="网关已连接，等待同步";
    connect(s,&QTcpSocket::readyRead,this,[this,s]{
        if(peer!=s)return;
        if(!lines.feed(s->readAll(),[this](auto raw){receive(raw);})){
            emit log("拒绝超长数据，关闭连接");s->abort();
        }
    });
    connect(s,&QTcpSocket::disconnected,this,[this,s]{
        deadline.stop();pending=0;synced=false;peer=nullptr;
        for(int i=0;i<3;i++)offline(i);
        notice="网关断开，等待重连";
        emit log(notice);emit changed();s->deleteLater();
    });
    emit log(notice);emit changed();
}
void Station::offline(int i){
    if(!nodes[i].online)return;
    nodes[i].online=false;
    record(wire::ids[i],wire::names[i]+"离线",armed);
    emit changed();
}
void Station::check(){
    for(int i=0;i<3;i++)
        if(nodes[i].online && clock.elapsed()-nodes[i].last>=6000)offline(i);
}
