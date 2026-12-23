#pragma once
#include <QtCore>
#include <QtNetwork>
namespace wire {
constexpr quint16 port=28665;
inline const QStringList ids={"D01","W01","P01"};
inline const QStringList names={"入户门","客厅窗","玄关人体感应"};
inline QString now(){return QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");}
inline QByteArray frame(QString kind,QString id,int seq,bool value){
    return QJsonDocument(QJsonObject{{"type",kind},{"id",id},{"seq",seq},
                         {"ts",now()},{"value",value}}).toJson(QJsonDocument::Compact)+'\n';
}
// 一次 readyRead 可能只含半条消息，也可能包含多行。
class Lines {
    QByteArray buffer;
public:
    void clear(){buffer.clear();}
    template<class Fn> bool feed(QByteArray chunk,Fn consume){
        buffer+=chunk;
        qsizetype pos;
        while((pos=buffer.indexOf('\n'))>=0){
            if(pos>4096) return false;
            auto raw=buffer.left(pos);
            buffer.remove(0,pos+1);
            consume(raw);
        }
        return buffer.size()<=4096;
    }
};
inline QJsonObject parse(const QByteArray &raw){
    auto o=QJsonDocument::fromJson(raw).object();
    auto type=o["type"].toString(), id=o["id"].toString();
    const bool sensor=(type=="state"||type=="beat"||type=="change"||type=="stored") && ids.contains(id);
    const bool gateway=(type=="request"||type=="arm"||type=="ack"||type=="sync"||type=="reject"||type=="query"||type=="mode") && id=="GW";
    if((type=="change"||type=="stored"||o.contains("key"))&&QUuid(o.value("key").toString()).isNull())return {};
    if(type=="change"&&!o.value("protected").isBool())return {};
    if((!sensor&&!gateway) || o["seq"].toInt()<=0 || !o["value"].isBool()
       || !QDateTime::fromString(o["ts"].toString(),"yyyy-MM-dd HH:mm:ss").isValid())return {};
    return o;
}
}
