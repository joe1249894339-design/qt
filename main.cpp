#include "monitor.h"
int main(int argc,char **argv){
    QApplication app(argc,argv);ui::theme();
    auto path=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(path);
    Monitor m(path+"/events.db");m.show();return app.exec();
}
