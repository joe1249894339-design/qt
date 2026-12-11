#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QMutex>
#include <QObject>
#include <QSemaphore>
#include <QSet>
#include <QStringList>
#include <QTcpServer>
#include <QThreadPool>

#include <functional>

class ClientSession;
class QFile;

/**
 * 只负责“拿描述符”的 QTcpServer。
 *
 * 默认实现会 new 一个 QTcpSocket 交给上层，而那个 socket 属于主线程；
 * 我们希望在会话线程里建 socket，所以这里只把裸描述符交出去，
 * QTcpServer 不再持有任何 socket 对象。
 */
class SessionServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit SessionServer(QObject *parent = nullptr);

    void setAdopter(std::function<void(qintptr)> adopter) { m_adopter = std::move(adopter); }

protected:
    void incomingConnection(qintptr socketDescriptor) override;

private:
    std::function<void(qintptr)> m_adopter;
};

/**
 * 服务器核心：监听、登录、广播、私聊、用户列表、日志。
 * 所有成员都在主线程访问，因此用户表不需要额外加锁；
 * 与工作线程的交互全部走 ClientSession 的信号/队列。
 */
class ChatServer : public QObject
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer() override;

    bool start(quint16 port, int maxThreads);
    void stop();
    bool isListening() const;

    quint16 port() const { return m_port; }
    int maxThreads() const { return m_pool.maxThreadCount(); }
    int onlineCount() const { return m_users.size(); }
    QStringList onlineUsers() const;

    struct UserInfo
    {
        QString name;
        QString peer;
        QDateTime connectedAt;
        int messages = 0;
    };
    QVector<UserInfo> userInfos() const;

    QString logFilePath() const { return m_logPath; }

    QSemaphore *writeSlots() { return &m_writeSlots; }
    // 线程安全：会话线程也会调用，写入同一个日志文件
    void appendLog(const QString &level, const QString &text);

signals:
    void stateChanged(bool listening, const QString &info);
    void logLine(const QString &level, const QString &line);
    void usersChanged(const QStringList &users);
    void logFileOpened(const QString &path);

private slots:
    void adoptDescriptor(qintptr descriptor);
    void onFrame(ClientSession *session, const QJsonObject &object);
    void onSessionClosed(ClientSession *session, const QString &reason);

private:
    void handleLogin(ClientSession *session, const QJsonObject &object);
    void handleChat(ClientSession *session, const QJsonObject &object);
    void handlePrivate(ClientSession *session, const QJsonObject &object);

    void send(ClientSession *session, const QJsonObject &object);
    void broadcast(const QJsonObject &object, ClientSession *except = nullptr);
    void broadcastUserList();
    void detachSession(ClientSession *session, const QString &reason);
    void openLogFile();
    void closeLogFile();

    SessionServer *m_tcp = nullptr;
    QThreadPool m_pool;
    QSemaphore m_writeSlots{4}; // 最多 4 个线程同时写 socket
    QHash<QString, ClientSession *> m_users; // 昵称 -> 会话
    QSet<ClientSession *> m_sessions;
    quint16 m_port = 0;
    QFile *m_logFile = nullptr;
    QMutex m_logMutex;
    QString m_logPath;
};

#endif // CHATSERVER_H
