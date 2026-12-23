#pragma once
#include "protocol.h"
class Gateway:public QObject {
    Q_OBJECT
    wire::Lines input;
    QTimer timer;
    QString config;
    int serial=0;
    quint16 port;
    QByteArray previous;
public:
    QTcpSocket socket;
    bool temporaryMode=false;
    bool armed=false,drop=false,automatic=true;
    bool enabled[3]={true,true,true},active[3]={};
    explicit Gateway(quint16 port=wire::port,QString settings={});
    void start(){if(socket.state()==QTcpSocket::UnconnectedState)
        socket.connectToHost(QHostAddress::LocalHost,port);}
    bool online()const{return socket.state()==QTcpSocket::ConnectedState;}
    void send(QByteArray data){
        if(online()){socket.write(data);emit log("发送  "+QString::fromUtf8(data.trimmed()));}
    }
    void report(int i,QString type="state"){
        if(!enabled[i]||!online())return;
        previous=wire::frame(type,wire::ids[i],++serial,active[i]);send(previous);
    }
    void requestMode(bool on){send(wire::frame("request","GW",++serial,on));}
    void replay(){send(previous);}
signals:
    void changed();
    void rejected(QString reason);
    void log(QString text);
};
