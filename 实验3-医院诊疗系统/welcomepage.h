#ifndef WELCOMEPAGE_H
#define WELCOMEPAGE_H

#include <QWidget>

/**
 * @brief 欢迎页（QStackedWidget 的第 0 页）
 *
 * 提供进入各功能模块的入口。本实验必做部分只有患者信息管理，
 * 医生/科室管理为选做内容，未实现。
 */
class WelcomePage : public QWidget
{
    Q_OBJECT

public:
    explicit WelcomePage(QWidget *parent = nullptr);

signals:
    void patientModuleRequested();

private:
    void setupUi();
};

#endif // WELCOMEPAGE_H
