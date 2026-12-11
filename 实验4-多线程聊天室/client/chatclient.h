#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTcpSocket>

/**
 * 客户端通讯层：连接、登录、收发帧。
 * 这个类只负责协议与连接状态，不碰界面；
 * 界面通过信号得到结果，因此换界面不需要改通讯代码。
 */
class ChatClient : public QObject
{
    Q_OBJECT
public:
    explicit ChatClient(QObject *parent = nullptr);

    void connectToServer(const QString &host, quint16 port, const QString &name);
    void disconnectFromServer();
    void sendChat(const QString &text);
    void sendPrivateMessage(const QString &to, const QString &text);

    bool isConnected() const;
    bool isLoggedIn() const { return m_loggedIn; }
    QString userName() const { return m_name; }
    QString serverAddress() const;

signals:
    void connectedToHost();
    void loginSucceeded(const QString &name);
    void loginFailed(const QString &reason);
    void connectionFailed(const QString &reason);
    void disconnected(const QString &reason);
    void chatMessage(const QString &from, const QString &text, const QString &time);
    void privateMessage(const QString &from, const QString &to, const QString &text,
                        const QString &time);
    void systemMessage(const QString &text, const QString &time);
    void userListChanged(const QStringList &users);
    void logMessage(const QString &level, const QString &text);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onSocketError(QAbstractSocket::SocketError error);

private:
    void handleFrame(const QJsonObject &object);
    void sendFrame(const QJsonObject &object);

    QTcpSocket m_socket;
    QByteArray m_buffer;
    QString m_name;
    QString m_host;
    quint16 m_port = 0;
    bool m_loggedIn = false;
    bool m_manualClose = false;
};

#endif // CHATCLIENT_H
