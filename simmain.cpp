#include "simulator.h"
int main(int argc,char **argv){
    QApplication app(argc,argv);ui::theme();
    const bool verify=app.arguments().contains("--verify");
    auto dir=ui::dataDir();
    QString settings=dir+(verify?"/check-"+QUuid::createUuid().toString()+".ini":"/gateway.ini");
    auto cleanup=qScopeGuard([&]{if(verify)QFile::remove(settings);});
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
            if(s.leave->isEnabled()){s.leave->click();s.both->click();}
            if(s.link.armed&&s.link.active[0]&&s.link.active[1]&&s.link.active[2]){
                poll.stop();
                QFile saved(settings);
                if(s.link.temporaryMode||!saved.open(QIODevice::ReadOnly)||!saved.readAll().contains("armed=true")){
                    QCoreApplication::exit(3);return;
                }
                QTimer::singleShot(500,&app,&QCoreApplication::quit);
            }
        });
        poll.start(100);
        return app.exec();
    }
    return app.exec();
}
