#include "monitor.h"
int main(int argc,char **argv){
    QApplication app(argc,argv);ui::theme();
    auto path=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    const bool verify=app.arguments().contains("--verify");
    if(!verify)QDir().mkpath(path);
    Monitor m(verify?":memory:":path+"/events.db",verify?28662:wire::port);
    if(!verify)m.show();
    else{
        // 独立端口与内存库，不碰用户正在使用的防区或历史记录。
        QTimer::singleShot(12000,&app,[]{QCoreApplication::exit(2);});
        QObject::connect(&m.core,&Station::changed,&m,[&]{
            if(!m.core.synced||!m.core.nodes[2].online)return;
            if(!m.core.armed&&!m.core.pending)m.core.command(true);
            if(m.core.armed&&m.core.events.pending()==1)
                QTimer::singleShot(200,&app,&QCoreApplication::quit);
        });
    }
    return app.exec();
}
