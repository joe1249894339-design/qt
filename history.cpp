#include "monitor.h"
void Monitor::historyPage(){
    auto page=new QWidget;stack->addWidget(page);
    auto v=new QVBoxLayout(page);v->setContentsMargins(0,0,0,0);v->setSpacing(10);
    auto h=ui::row(v);
    filter->addItems({"全部记录","待确认","已确认","全部告警"});
    node->addItem("全部节点");node->addItems(wire::names);
    search->setPlaceholderText("搜索事件或日期，如 2026-12-22");search->setClearButtonEnabled(true);
    h->addWidget(filter);h->addWidget(node);h->addWidget(search,1);h->addWidget(ack);
    table->setModel(&model);table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);table->verticalHeader()->hide();table->setShowGrid(false);
    table->verticalHeader()->setDefaultSectionSize(34);
    // 首次查询之后模型才有六列，可按实际列号分配宽度。
    reload();
    for(int i:{1,5})table->setColumnWidth(i,185);
    table->setColumnWidth(0,68);table->setColumnWidth(2,85);
    table->horizontalHeader()->setSectionResizeMode(3,QHeaderView::Stretch);
    v->addWidget(table,1);
    connect(table->selectionModel(),&QItemSelectionModel::selectionChanged,this,&Monitor::selection);
    connect(filter,&QComboBox::currentIndexChanged,this,&Monitor::reload);
    connect(node,&QComboBox::currentIndexChanged,this,&Monitor::reload);
    connect(search,&QLineEdit::textChanged,this,&Monitor::reload);
    connect(ack,&QPushButton::clicked,this,[this]{
        int id=model.index(table->currentIndex().row(),0).data().toInt();
        if(core.events.confirm(id))core.notice="已确认告警 #"+QString::number(id);
        reload();refresh();
    });
}
void Monitor::selection(){
    ack->setEnabled(table->selectionModel()->hasSelection()&&
        model.index(table->currentIndex().row(),4).data().toString()=="待确认");
}
void Monitor::reload(){
    const int row=table->currentIndex().row();
    const auto id=model.index(row,0).data();
    bool restore=table->selectionModel()->hasSelection()&&id.isValid();
    model.reload(core.events.db,filter->currentIndex(),node->currentIndex(),search->text().trimmed());
    // 新事件可能插到首行，使用主键恢复选择。
    if(restore){
        int i=0;
        for(;;){
            for(;i<model.rowCount();++i)if(model.index(i,0).data()==id){
                table->selectRow(i);selection();return;
            }
            if(!model.canFetchMore({}))break;
            model.fetchMore({});
        }
    }
    selection();
}
