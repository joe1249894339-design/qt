#pragma once
#include <QtSql>
#include "protocol.h"

// 同一条记录由事件编号定位，确认后保留触发时间和来源。
class Events {
    QString connection=QUuid::createUuid().toString();
public:
    QSqlDatabase db;
    QString error;
    explicit Events(QString path){
        db=QSqlDatabase::addDatabase("QSQLITE",connection);
        db.setDatabaseName(path);
        if(!db.open()){error=db.lastError().text();return;}
        QSqlQuery q(db);
        if(!q.exec("CREATE TABLE IF NOT EXISTS events("
                   "eid INTEGER PRIMARY KEY,stamp TEXT NOT NULL,node TEXT NOT NULL,"
                   "detail TEXT NOT NULL,alarm INTEGER NOT NULL,confirmed TEXT)"))
            error=q.lastError().text();
        if(error.isEmpty()&&!db.record("events").contains("source_key")&&
           !q.exec("ALTER TABLE events ADD COLUMN source_key TEXT"))error=q.lastError().text();
        if(error.isEmpty()&&!q.exec("CREATE UNIQUE INDEX IF NOT EXISTS event_source ON events(source_key)"))
            error=q.lastError().text();
        if(error.isEmpty()&&!q.exec("CREATE INDEX IF NOT EXISTS event_pending ON events(alarm,confirmed)"))
            error=q.lastError().text();
    }
    ~Events(){db.close();db={};QSqlDatabase::removeDatabase(connection);}
    bool add(QString id,QString detail,bool alarm=false,QString key={},QString stamp={},bool *inserted=nullptr){
        QSqlQuery q(db);
        q.prepare("INSERT INTO events(stamp,node,detail,alarm,source_key) VALUES(?,?,?,?,?) ON CONFLICT(source_key) DO NOTHING");
        q.addBindValue(stamp.isEmpty()?wire::now():stamp);q.addBindValue(id);
        q.addBindValue(detail);q.addBindValue(int(alarm));
        q.addBindValue(key.isEmpty()?QVariant():QVariant(key));
        if(q.exec()){if(inserted)*inserted=q.numRowsAffected()==1;return true;}
        error=q.lastError().text();return false;
    }
    bool confirm(int eid){
        QSqlQuery q(db);
        q.prepare("UPDATE events SET confirmed=? WHERE eid=? AND alarm=1 AND confirmed IS NULL");
        q.addBindValue(wire::now());q.addBindValue(eid);
        if(!q.exec()){error=q.lastError().text();return false;}
        return q.numRowsAffected()==1;
    }
    int pending(bool urgentOnly=false)const{
        QString sql="SELECT count(*) FROM events WHERE alarm=1 AND confirmed IS NULL";
        if(urgentOnly)sql+=" AND detail NOT LIKE '%离线'";
        QSqlQuery q(sql,db);
        return q.next()?q.value(0).toInt():-1;
    }
};
