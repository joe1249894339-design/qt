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
        if(error.isEmpty()&&!q.exec("CREATE INDEX IF NOT EXISTS event_pending ON events(alarm,confirmed)"))
            error=q.lastError().text();
    }
    ~Events(){db.close();db={};QSqlDatabase::removeDatabase(connection);}
    bool add(QString id,QString detail,bool alarm=false){
        QSqlQuery q(db);
        q.prepare("INSERT INTO events(stamp,node,detail,alarm) VALUES(?,?,?,?)");
        q.addBindValue(wire::now());q.addBindValue(id);
        q.addBindValue(detail);q.addBindValue(int(alarm));
        if(q.exec())return true;
        error=q.lastError().text();return false;
    }
    bool confirm(int eid){
        QSqlQuery q(db);
        q.prepare("UPDATE events SET confirmed=? WHERE eid=? AND alarm=1 AND confirmed IS NULL");
        q.addBindValue(wire::now());q.addBindValue(eid);
        if(!q.exec()){error=q.lastError().text();return false;}
        return q.numRowsAffected()==1;
    }
    int pending()const{
        QSqlQuery q("SELECT count(*) FROM events WHERE alarm=1 AND confirmed IS NULL",db);
        return q.next()?q.value(0).toInt():-1;
    }
};
