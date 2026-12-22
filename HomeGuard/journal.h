#pragma once
#include "style.h"
#include "station.h"
class Journal:public QSqlQueryModel {
public:
    using QSqlQueryModel::QSqlQueryModel;
    void reload(QSqlDatabase db,int filter,int node,QString keyword){
        QString sql="SELECT eid,stamp,node,detail,CASE WHEN alarm=0 THEN '事件' "
                    "WHEN confirmed IS NULL THEN '待确认' ELSE '已确认' END,"
                    "coalesce(confirmed,'—'),CASE WHEN alarm=0 THEN '普通' "
                    "WHEN detail LIKE '%离线' THEN '提醒' ELSE '紧急' END FROM events WHERE 1=1 ";
        if(filter==1)sql+=" AND alarm=1 AND confirmed IS NULL";
        if(filter==2)sql+=" AND confirmed IS NOT NULL";
        if(filter==3)sql+=" AND alarm=1";
        if(filter==4)sql+=" AND alarm=1 AND detail NOT LIKE '%离线'";
        if(filter==5)sql+=" AND alarm=1 AND detail LIKE '%离线'";
        if(node)sql+=" AND node=:node";
        if(!keyword.isEmpty())sql+=" AND (instr(detail,:term)>0 OR instr(stamp,:term)>0)";
        QSqlQuery q(db);q.prepare(sql+" ORDER BY eid DESC");
        if(node)q.bindValue(":node",wire::ids[node-1]);
        if(!keyword.isEmpty())q.bindValue(":term",keyword);
        q.exec();setQuery(std::move(q));
        QStringList headers={"编号","发生时间","来源","事件内容","处理状态","确认时间","级别"};
        for(int i=0;i<headers.size();i++)setHeaderData(i,Qt::Horizontal,headers[i]);
    }
    QVariant data(const QModelIndex &i,int role=Qt::DisplayRole)const override{
        if(role==Qt::TextAlignmentRole)return int(Qt::AlignCenter);
        if(role==Qt::ForegroundRole&&i.column()==6){
            auto t=QSqlQueryModel::data(i,Qt::DisplayRole).toString();
            return QColor(t=="紧急"?"#c24430":t=="提醒"?"#a46909":"#617888");
        }
        if(role==Qt::ForegroundRole&&i.column()==4){
            auto text=QSqlQueryModel::data(i,Qt::DisplayRole).toString();
            return QColor(text=="待确认"?"#c24430":text=="已确认"?"#08796f":"#617888");
        }
        return QSqlQueryModel::data(i,role);
    }
};
