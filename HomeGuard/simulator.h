#pragma once
#include "gateway.h"
#include "style.h"
class Simulator:public QWidget {
public:
    Gateway link;
    QPushButton *power,*fault,*repeat,*bad,*flip[3];
    QCheckBox *on[3];
    QLabel *status,*state[3];
    enum Scene { Idle, Leaving, Door, Window, Both, Motion, Returning, Waiting, Away, Held, Retry };
    Scene scene=Idle, queued=Idle;
    void choose(Scene next);
    QTimer clock;
    int step=0;
    int route[2]={-1,-1}; // -1 未开始，0 至 26 分别记录两条路线的进度
    QWidget *plan;
    QLabel *guide;
    QPushButton *leave,*home,*door,*windowIn,*both,*motion,*reset,*stay;
    explicit Simulator(quint16 port=wire::port,QString settings={});
    void refresh();
    void startScene(Scene next);
    void advance();
    void sensor(int i,bool active);
    void clearScene();
    void paintPlan(QPainter &p);
    void setupTools(QVBoxLayout *v);
    QString feedback;
};
