#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QStringList>
#include <QWidget>

class ChatClient;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTextBrowser;

/**
 * 客户端界面：连接栏、在线用户列表、聊天记录、输入区。
 * 私聊通过“在用户列表中选中某个用户”进入，选中“所有人”退出私聊。
 */
class ClientWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ClientWindow(QWidget *parent = nullptr);

    void autoConnect(const QString &host, quint16 port, const QString &name);
    // 调试/测试辅助：登录后按顺序自动发送这些消息（"@昵称 内容" 表示私聊）
    void queueAutoSend(const QStringList &messages);

private slots:
    void toggleConnection();
    void onLoginSucceeded(const QString &name);
    void onLoginFailed(const QString &reason);
    void onConnectionFailed(const QString &reason);
    void onDisconnected(const QString &reason);
    void onUserListChanged(const QStringList &users);
    void onSelectionChanged();
    void sendMessage();
    void onChatMessage(const QString &from, const QString &text, const QString &time);
    void onPrivateMessage(const QString &from, const QString &to, const QString &text,
                          const QString &time);
    void onSystemMessage(const QString &text, const QString &time);

private:
    void buildUi();
    void setBanner(const QString &text, const QString &level = QStringLiteral("error"));
    void hideBanner();
    void appendHtml(const QString &html);
    void setConnectedUi(bool loggedIn);
    QString colorForName(const QString &name) const;
    void sendNextAutoMessage();

    ChatClient *m_client = nullptr;

    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_hostEdit = nullptr;
    QSpinBox *m_portBox = nullptr;
    QPushButton *m_toggleButton = nullptr;
    QLabel *m_banner = nullptr;
    QLabel *m_hintLabel = nullptr;
    QLabel *m_privateChip = nullptr;
    QListWidget *m_userList = nullptr;
    QTextBrowser *m_chatView = nullptr;
    QLineEdit *m_input = nullptr;
    QPushButton *m_sendButton = nullptr;

    QString m_privateTarget;
    QStringList m_autoMessages;
    bool m_loggedIn = false;
};

#endif // CLIENTWINDOW_H
