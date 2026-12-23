#include "station.h"

Station::Station(QString path,quint16 port):events(path){
    clock.start();
    connect(&server,&QTcpServer::newConnection,this,&Station::accept);
    if(!server.listen(QHostAddress::LocalHost,port))
        notice="监听失败  "+server.errorString();
    connect(&tick,&QTimer::timeout,this,&Station::check);
    tick.start(250);
    deadline.setSingleShot(true);
    connect(&deadline,&QTimer::timeout,this,[this]{
        if(!peer)return;
        if(query){
            emit log("模式查询无应答，重新连接");
            peer->abort();return;
        }
        // 控制失应不等于三个传感器都失联。先在原连接上回读模式。
        emit log("应答超时 #"+QString::number(pending));
        pending=0;synced=false;query=++serial;
        auto request=wire::frame("query","GW",query,false);
        peer->write(request);emit log("发送  "+QString::fromUtf8(request.trimmed()));
        deadline.start(3000);
        notice="应答超时，正在核对模式";emit changed();
    });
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
        query=0;
        for(auto &n:nodes)n.online=false;
        record("GW","网关离线",armed);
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
void Station::command(bool on){
    if(!peer||!synced||pending||on==armed)return;
    if(on){
        for(auto &n:nodes)if(!n.online||n.active){
            notice="请先恢复全部节点并解除触发";emit changed();return;
        }
    }
    pending=++serial;target=on;
    auto out=wire::frame("arm","GW",pending,on);
    peer->write(out);emit log("发送  "+QString::fromUtf8(out.trimmed()));
    notice="等待应答 #"+QString::number(pending);
    deadline.start(3000);emit changed();
}
void Station::receive(QByteArray raw){
    emit log("接收  "+QString::fromUtf8(raw.left(220)));
    const auto o=wire::parse(raw);
    // 非 const operator[] 会给空对象插入键。读取字段之前就拦截错误。
    if(o.isEmpty()){emit log("拒绝非法报文");return;}
    auto type=o["type"].toString(),id=o["id"].toString();
    const int seq=o["seq"].toInt();
    const bool v=o["value"].toBool();
    if(type=="request"){command(v);return;}
    if(type=="arm"||type=="stored"){emit log("拒绝非法报文");return;}
    if(id=="GW"){
        const bool accept=(type=="sync"&&!synced&&!query) ||
            (type=="mode"&&query==seq) ||
            (type=="ack"&&seq==pending&&v==target) ||
            (type=="reject"&&seq==pending);
        if(!accept){emit log("忽略非当前应答");return;}
        const bool newlyArmed=!armed&&v;
        deadline.stop();query=0;pending=0;armed=v;synced=true;
        notice=type=="reject"?"切换被拒绝，请检查节点和配置":
               type=="mode"?"应答超时，已核对实际模式":
               type=="ack"?"命令 #"+QString::number(seq)+" 已应答":"网关模式已同步";
        record(id,type=="reject"?"模式切换被拒绝":armed?"已布防":"已撤防");
        if(newlyArmed)for(int j=0;j<3;j++){
            if(nodes[j].online&&nodes[j].active)
                record(wire::ids[j],wire::names[j]+"布防时已触发",true);
        }
        emit changed();return;
    }
    int i=wire::ids.indexOf(id);
    if(i<0)return;
    auto &n=nodes[i];
    if(seq<=n.seq){emit log("忽略重复或过期序号");return;}
    bool first=!n.online,edge=n.active!=v;
    n={seq,true,v,clock.elapsed(),wire::now().right(8)};
    if(first)record(id,wire::names[i]+"上线");
    const bool change=type=="change";
    if(change||edge||(first&&v)){
        auto state=i==2?(v?"检测到活动":"恢复静止"):(v?"开启":"关闭");
        auto key=o.value("key").toString();
        const bool alarm=v&&(change?o.value("protected").toBool():armed);
        auto stamp=change?o.value("ts").toString():QString();
        auto detail=wire::names[i]+state;
        if(change&&o.value("delayed").toBool())detail+="（断线补传）";
        if(record(id,detail,alarm,key,stamp)&&change){
            // 入库或确认已存在后才通知网关清理该条缓存。
            auto ack=QJsonDocument::fromJson(wire::frame("stored",id,seq,v)).object();
            ack.insert("key",key);
            peer->write(QJsonDocument(ack).toJson(QJsonDocument::Compact)+'\n');
        }
    }
    emit changed();
}
void Station::check(){
    for(int i=0;i<3;i++)
        if(nodes[i].online && clock.elapsed()-nodes[i].last>=6000)offline(i);
}
