#include "monitor.h"
int main(int argc,char **argv){
    QApplication app(argc,argv);ui::theme();

    const bool verify=app.arguments().contains("--verify");

    auto dbPath=ui::dataDir()+(verify?"/check-"+QUuid::createUuid().toString()+".db":"/events.db");
    auto cleanup=qScopeGuard([&]{if(verify)QFile::remove(dbPath);});
    Monitor m(dbPath,verify?28662:wire::port);
    if(!verify){
        if(!m.core.port()){
            QMessageBox::warning(nullptr,"监测台无法启动","请先关闭旧版监测台并检查本机端口 28665。");
            return 1;
        }
        auto area=m.screen()->availableGeometry();
        m.resize(qMin(area.width()-28,1060),qMin(area.height()-56,705));
        m.move(area.left()+8,area.top()+8);
        m.show();
    }
    else{
        // 独立端口与同目录测试库，不碰用户正在使用的防区或历史记录。
        QTimer::singleShot(22000,&app,[]{QCoreApplication::exit(2);});
        QObject::connect(&m.core,&Station::changed,&m,[&]{
            if(!m.core.synced||!m.core.nodes[2].online)return;
            if(m.core.armed&&m.core.events.pending()==3&&m.core.nodes[0].active&&m.core.nodes[1].active&&m.core.nodes[2].active)
                QTimer::singleShot(200,&app,&QCoreApplication::quit);
        });
    }
    return app.exec();
}
