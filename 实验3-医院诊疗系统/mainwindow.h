#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QStackedWidget;
class QLabel;
class QAction;
class WelcomePage;
class PatientPage;

/**
 * @brief 主窗口
 *
 * 用 QStackedWidget 管理“欢迎页 / 患者管理页”两个页面，
 * 工具栏用代码方式定制（QToolBar + QAction + QWidget），
 * 状态栏左侧固定显示开发者学号、姓名（实验要求）。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(const QString &userName, const QString &fullName,
                        QWidget *parent = nullptr);

    /// 页面索引
    enum PageIndex { PageWelcome = 0, PagePatient = 1 };

    void showPatientPage();

private slots:
    void onBackClicked();
    void onLogoutClicked();
    void showStatusMessage(const QString &text);

private:
    void setupUi();
    void switchPage(int index);

    QStackedWidget *m_stack = nullptr;
    WelcomePage    *m_welcomePage = nullptr;
    PatientPage    *m_patientPage = nullptr;
    QLabel         *m_titleLabel = nullptr;
    QAction        *m_backAction = nullptr;
    QLabel         *m_statusLabel = nullptr;   // 学号、姓名（常驻显示）
    QLabel         *m_hintLabel = nullptr;     // 操作提示（临时显示）
    QLabel         *m_dbLabel = nullptr;

    QString m_userName;
    QString m_fullName;
};

#endif // MAINWINDOW_H
