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
    if(!verify){
        auto area=s.screen()->availableGeometry();
        s.resize(qMin(area.width()-26,940),qMin(area.height()-54,626));
        s.move(qMax(area.left(),area.right()-s.width()-20),area.top()+20);
        s.show();s.raise();s.activateWindow();
    }
    else{
        QTimer::singleShot(22000,&app,[]{QCoreApplication::exit(2);});
        QTimer poll;
        QObject::connect(&poll,&QTimer::timeout,&s,[&]{
            if(!s.link.online())return;
            if(s.leave->isEnabled())s.leave->click();
            if(s.link.armed&&!s.link.active[1]){
                s.windowIn->click();
            }else if(s.link.active[1]&&s.link.active[2]){
                poll.stop();
                QTimer::singleShot(500,&app,&QCoreApplication::quit);
            }
        });
        poll.start(100);
        return app.exec();
    }
    return app.exec();
}
