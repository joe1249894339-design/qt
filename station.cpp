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
        emit log("应答超时 #"+QString::number(pending));
        pending=0;synced=false;
        if(peer)peer->abort();
        notice="应答超时，等待重新同步";emit changed();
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
    if(type=="arm"){emit log("拒绝非法报文");return;}
    if(type=="sync"||type=="ack"){
        if(type=="sync"?synced:(seq!=pending||v!=target)){
            emit log("忽略非当前应答");return;
        }
        deadline.stop();pending=0;armed=v;synced=true;
        notice=(type=="ack"?"命令 #"+QString::number(seq)+" 已应答":"网关模式已同步");
        record(id,armed?"已布防":"已撤防");emit changed();return;
    }
    int i=wire::ids.indexOf(id);
    if(i<0)return;
    auto &n=nodes[i];
    if(seq<=n.seq){emit log("忽略重复或过期序号");return;}
    bool first=!n.online,edge=n.active!=v;
    n={seq,true,v,clock.elapsed(),wire::now().right(8)};
    if(first)record(id,wire::names[i]+"上线");
    if(edge||(first&&v)){
        auto state=i==2?(v?"检测到活动":"恢复静止"):(v?"开启":"关闭");
        record(id,wire::names[i]+state,armed&&v);
    }
    emit changed();
}
void Station::check(){
    for(int i=0;i<3;i++)
        if(nodes[i].online && clock.elapsed()-nodes[i].last>=6000)offline(i);
}
