#include "gateway.h"
Gateway::Gateway(quint16 p,QString settings):config(settings),port(p){
    if(!config.isEmpty()){
        QFile file(config);
        if(file.open(QIODevice::ReadOnly)){
            while(!file.atEnd()){
                auto line=file.readLine().trimmed();
                if(line.startsWith("state=")){
                    const auto saved=QJsonDocument::fromJson(QByteArray::fromBase64(line.mid(6))).object();
                    for(int i=0;i<3;i++){
                        latest[i]=saved.value(wire::ids[i]).toObject();
                        active[i]=latest[i].value("value").toBool();
                    }
                    for(auto item:saved.value("outbox").toArray())
                        if(item.isObject())outbox.append(item.toObject());
                }
                line=line.toLower();
                if(line.startsWith("armed="))armed=(line.mid(6)=="true"||line.mid(6)=="1");
            }
        }
    }
    connect(&socket,&QTcpSocket::connected,this,[this]{
        input.clear();serial=0;previous.clear();
        send(wire::frame("sync","GW",++serial,armed));
        // 补传先于当前快照，保持断线期间每次开关的原始顺序。
        for(const auto &event:std::as_const(outbox))transmit(event,true);
        for(int i=0;i<3;i++)report(i);
        emit changed();
    });
    connect(&socket,&QTcpSocket::disconnected,this,&Gateway::changed);
    connect(&socket,&QTcpSocket::readyRead,this,[this]{
        if(!input.feed(socket.readAll(),[this](auto raw){
            emit log("接收  "+QString::fromUtf8(raw));
            const auto o=wire::parse(raw);
            int seq=o["seq"].toInt();
            if(o["type"]=="stored"){acknowledge(o["key"].toString());return;}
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
            armed=request;saveState();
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

void Gateway::saveState(){
    if(config.isEmpty())return;
    QJsonObject state;
    for(int i=0;i<3;i++)state.insert(wire::ids[i],latest[i]);
    QJsonArray pending;
    for(const auto &event:std::as_const(outbox))pending.append(event);
    state.insert("outbox",pending);
    QByteArray data=armed?"[General]\narmed=true\n":"[General]\narmed=false\n";
    data+="state="+QJsonDocument(state).toJson(QJsonDocument::Compact).toBase64()+"\n";
    QSaveFile file(config);
    temporaryMode=!file.open(QIODevice::WriteOnly)||file.write(data)!=data.size()||!file.commit();
    if(temporaryMode)emit log("状态仅本次有效  "+file.errorString());
}

void Gateway::change(int i,bool value){
    if(active[i]==value)return;
    active[i]=value;
    auto &event=latest[i];
    event={{"key",QUuid::createUuid().toString(QUuid::WithoutBraces)},{"id",wire::ids[i]},
           {"ts",wire::now()},{"value",value},{"protected",armed}};
    if(enabled[i])outbox.append(event);
    saveState();
    if(enabled[i]&&online())transmit(event,false);
}

void Gateway::transmit(QJsonObject event,bool replayed){
    event.insert("type","change");event.insert("seq",++serial);
    event.insert("delayed",replayed);
    previous=QJsonDocument(event).toJson(QJsonDocument::Compact)+'\n';
    send(previous);
}

void Gateway::report(int i,QString type){
    if(!enabled[i]||!online())return;
    auto snapshot=QJsonDocument::fromJson(wire::frame(type,wire::ids[i],++serial,active[i])).object();
    if(!latest[i].isEmpty())snapshot.insert("key",latest[i].value("key"));
    previous=QJsonDocument(snapshot).toJson(QJsonDocument::Compact)+'\n';
    send(previous);
}

void Gateway::acknowledge(QString key){
    if(key.isEmpty())return;
    for(int i=0;i<outbox.size();++i){
        if(outbox.at(i).value("key").toString()!=key)continue;
        outbox.removeAt(i);saveState();return;
    }
}
