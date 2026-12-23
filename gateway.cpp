#include "gateway.h"
Gateway::Gateway(quint16 p,QString settings):config(settings),port(p){
    if(!config.isEmpty()){
        QFile file(config);
        if(file.open(QIODevice::ReadOnly)){
            while(!file.atEnd()){
                auto line=file.readLine().trimmed().toLower();
                if(line.startsWith("armed="))armed=(line.mid(6)=="true"||line.mid(6)=="1");
            }
        }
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
            // 只维护一个布尔值，直接原子替换兼容旧格式的 INI。
            // 不让持久化失败取消实时布防，界面明确显示本次会话模式。
            if(!config.isEmpty()){
                QSaveFile file(config);
                const QByteArray data=request?"[General]\narmed=true\n":"[General]\narmed=false\n";
                temporaryMode=!file.open(QIODevice::WriteOnly) ||
                              file.write(data)!=data.size() || !file.commit();
                if(temporaryMode)emit log("配置未保存，本次切换仍生效  "+file.errorString());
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
