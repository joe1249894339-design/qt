#pragma once
#include <QtWidgets>
namespace ui {
inline QString dataDir(){
    auto dir=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    // 临时沙盒目录每次启动都会变化。优先使用应用旁的固定数据目录。
    auto local=QCoreApplication::applicationDirPath()+"/data/"+QCoreApplication::applicationName();
    if(dir.contains("#!sandbox.",Qt::CaseInsensitive)&&QDir().mkpath(local))return local;
    if(!dir.isEmpty()&&QDir().mkpath(dir)){
        QTemporaryFile probe(dir+"/write-XXXXXX");
        if(probe.open())return dir;
    }
    QDir().mkpath(local);return local;
}
inline void theme(){
    QApplication::setStyle("Fusion");
    qApp->setStyleSheet(R"(
    QWidget {font-family:"Microsoft YaHei","Microsoft YaHei UI",Arial;font-size:14px;color:#18364a}
    QWidget#page {background:#f1f5f8}
    QFrame#box, QTableView, QPlainTextEdit {background:white;border:1px solid #d9e3ea;border-radius:9px}
    QFrame#banner {background:#112f43;border-radius:11px}
    QLabel#title {color:white;font-size:23px;font-weight:700}
    QLabel#sub {color:#a5c7d4;font-size:13px}
    QLabel#hint {color:#536f81;font-size:13px}
    QLabel#bold {font-size:16px;font-weight:bold}
    QLabel#value {font-size:23px;font-weight:bold}
    QLabel#tag {color:#8be8cf;font-size:16px;font-weight:bold}
    QPushButton,QComboBox,QLineEdit {background:white;border:1px solid #cfdee7;padding:7px 12px;border-radius:6px}
    QPushButton {font-weight:600}
    QPushButton:hover {background:#e2f4f1;border-color:#259987}
    QPushButton#go,QPushButton:checked {background:#08796f;border-color:#08796f;color:white}
    QPushButton#go:hover {background:#08645e}
    QPushButton:disabled,QPushButton#go:disabled {color:#8da3b1;background:#e8eef3;border-color:#dae4ea}
    QHeaderView::section {background:#e3ecf1;color:#476578;padding:8px 5px;border:0;text-align:left}
    QTableView {selection-background-color:#ddf3ee;selection-color:#122e42;alternate-background-color:#f6fafc}
    QPlainTextEdit {font-family:Consolas,"Microsoft YaHei UI";padding:9px;font-size:13px}
    QCheckBox {spacing:6px}
    )");
}
inline bool owner(QWidget *parent){
    QInputDialog pin(parent);
    pin.setWindowTitle("主人回家 · 模拟验证");
    pin.setLabelText("请输入演示 PIN（2468）以撤防");
    pin.setTextEchoMode(QLineEdit::Password);
    pin.setOkButtonText("确认撤防");
    pin.setCancelButtonText("取消");
    pin.setStyleSheet("QInputDialog {background:#17364b;} QInputDialog QLabel {color:#ffffff; font-weight:bold;} QInputDialog QLineEdit {color:#102e41; background:#ffffff;}");
    if(pin.exec()!=QDialog::Accepted)return false;
    if(pin.textValue()=="2468")return true;
    QMessageBox warning(QMessageBox::Warning,"验证失败","演示 PIN 错误，仍保持布防。",QMessageBox::Ok,parent);
    warning.setStyleSheet("QMessageBox {background:#17364b;} QMessageBox QLabel {color:white;}");
    warning.button(QMessageBox::Ok)->setText("知道了");
    warning.exec();
    return false;
}
inline QLabel* label(QString text,QString role=""){
    auto l=new QLabel(text);l->setObjectName(role);return l;
}
inline QPushButton* button(QString text,bool primary=false){
    auto b=new QPushButton(text);if(primary)b->setObjectName("go");return b;
}
inline QHBoxLayout* row(QVBoxLayout *v){
    auto h=new QHBoxLayout;h->setSpacing(10);v->addLayout(h);return h;
}
inline QVBoxLayout* page(QWidget *w,QString name,int width,int height){
    w->setObjectName("page");w->setWindowTitle(name);w->resize(width,height);
    auto v=new QVBoxLayout(w);v->setContentsMargins(20,18,20,18);v->setSpacing(13);
    return v;
}
inline QLabel* header(QVBoxLayout* v,QString name,QString info){
    auto panel=new QFrame;panel->setObjectName("banner");
    auto h=new QHBoxLayout(panel);h->setContentsMargins(20,13,20,13);
    auto a=new QVBoxLayout;a->addWidget(label(name,"title"));a->addWidget(label(info,"sub"));
    h->addLayout(a);h->addStretch();auto status=label("","tag");h->addWidget(status);v->addWidget(panel);
    return status;
}
inline QPlainTextEdit* console(){
    auto log=new QPlainTextEdit;log->setReadOnly(true);log->setMaximumBlockCount(400);
    return log;
}
}
