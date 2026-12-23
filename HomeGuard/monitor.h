#pragma once
#include "journal.h"
class Monitor:public QWidget {
public:
    Station core;
    QTimer pulse;
    QDialog *alert=nullptr;
    QLabel *message=nullptr;
    QStringList triggers;
    void warn(QString detail);
    QCheckBox *sound=new QCheckBox("提示音");
    QLabel *lamp=ui::label("");
    QPushButton *stats=ui::button("七日统计");
    bool exportCsv(QString filename);
    int today=0;
    void counts();
    Journal model;
    QTableView *table=new QTableView;
    QStackedWidget *stack=new QStackedWidget;
    QPlainTextEdit *log=ui::console();
    QComboBox *filter=new QComboBox,*node=new QComboBox;
    QLineEdit *search=new QLineEdit;
    QPushButton *arm=ui::button("布防",true),*disarm=ui::button("撤防");
    QPushButton *ack=ui::button("确认告警",true),*logs=ui::button("通信日志");
    QLabel *status,*summary,*note,*values[3],*times[3];
    explicit Monitor(QString path,quint16 port=wire::port);
    void refresh();
    void reload();
    void historyPage();
    void selection();
};
