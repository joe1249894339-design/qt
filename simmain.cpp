#include "simulator.h"
int main(int argc,char **argv){
    QApplication app(argc,argv);ui::theme();
    Simulator s;s.show();return app.exec();
}
