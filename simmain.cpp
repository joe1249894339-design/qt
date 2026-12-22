#include "simulator.h"
int main(int argc,char **argv){
    QApplication app(argc,argv);ui::theme();
    const bool verify=app.arguments().contains("--verify");
    QString settings;
    if(!verify){
        auto dir=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        QDir().mkpath(dir);settings=dir+"/gateway.ini";
    }
    Simulator s(verify?28662:wire::port,settings);
    if(!verify)s.show();
    else{
        QTimer::singleShot(12000,&app,[]{QCoreApplication::exit(2);});
        QObject::connect(&s.link,&Gateway::changed,&s,[&]{
            if(s.link.armed&&!s.link.active[1]){
                s.flip[1]->click();
                QTimer::singleShot(500,&app,&QCoreApplication::quit);
            }
        });
    }
    return app.exec();
}
