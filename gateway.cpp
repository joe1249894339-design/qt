#include "gateway.h"
Gateway::Gateway(quint16 p,QString settings):config(settings),port(p){
    if(!config.isEmpty()){
        QSettings store(config,QSettings::IniFormat);
        armed=store.value("armed",false).toBool();
    }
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
            const auto o=wire::parse(raw);
            int seq=o["seq"].toInt();
            if(o["type"]=="query"){
                send(wire::frame("mode","GW",seq,armed));return;
            }
            if(o["type"]!="arm")return;
            if(drop){drop=false;emit log("已丢弃本次命令，模拟超时");emit changed();return;}
            const bool request=o["value"].toBool();
            // 执行瞬间重新检查，不能仅依赖监测端点击时的状态。
            if(request)for(int i=0;i<3;i++)if(!enabled[i]||active[i]){
                send(wire::frame("reject","GW",seq,armed));emit rejected("请恢复上报并关闭门窗后重试");return;
            }
            if(!config.isEmpty()){
                QSettings store(config,QSettings::IniFormat);
                store.setValue("armed",request);store.sync();
                if(store.status()!=QSettings::NoError){
                    emit log("保存模式失败，拒绝切换");
                    send(wire::frame("reject","GW",seq,armed));emit rejected("模式保存失败，请检查配置目录写入权限");return;
                }
            }
            armed=request;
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
