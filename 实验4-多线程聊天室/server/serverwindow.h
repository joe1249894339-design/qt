#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QWidget>

class ChatServer;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

/**
 * 服务器界面：监听端口、启动/停止、在线用户表、运行日志。
 * 界面只调用 ChatServer 的接口，并通过信号接收状态与日志，
 * 不直接触碰任何 socket 或线程对象。
 */
class ServerWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);

    void startListening(quint16 port, int maxThreads);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void toggleServer();
    void onStateChanged(bool listening, const QString &info);
    void onLogLine(const QString &level, const QString &line);
    void refreshUsers(const QStringList &users);
    void openLogFolder();

private:
    void buildUi();
    void appendLogHtml(const QString &level, const QString &line);

    ChatServer *m_server = nullptr;
    QSpinBox *m_portBox = nullptr;
    QSpinBox *m_threadBox = nullptr;
    QPushButton *m_toggleButton = nullptr;
    QLabel *m_stateLabel = nullptr;
    QLabel *m_countLabel = nullptr;
    QLabel *m_threadLabel = nullptr;
    QLabel *m_logPathLabel = nullptr;
    QTableWidget *m_userTable = nullptr;
    QPlainTextEdit *m_logView = nullptr;
};

#endif // SERVERWINDOW_H
