#ifndef CLIENTSESSION_H
#define CLIENTSESSION_H

#include <QDateTime>
#include <QMutex>
#include <QObject>
#include <QQueue>
#include <QRunnable>
#include <QString>

class ChatServer;
class QTcpSocket;

/**
 * 一个客户端连接对应的会话对象。
 *
 * 继承 QRunnable：由 QThreadPool 分配线程执行 run()。
 * run() 在自己的线程里创建 QTcpSocket 并进入局部 QEventLoop，
 * 因此该连接的收包、解包、写 socket 全部发生在同一个工作线程中，
 * 主线程（界面线程）只处理业务逻辑，不会被网络 I/O 阻塞。
 *
 * 两个线程之间只通过下面两条通道通信：
 *   主线程 -> 工作线程：deliver() 把帧放进加锁的待发队列，
 *                       再用 QueuedConnection 唤醒工作线程写 socket；
 *   工作线程 -> 主线程：frameReceived / closed 信号（自动排队到主线程）。
 */
class ClientSession : public QObject, public QRunnable
{
    Q_OBJECT
public:
    explicit ClientSession(qintptr descriptor, ChatServer *server);
    ~ClientSession() override;

    void run() override;

    // 任意线程调用：把已编码的帧投递给该客户端
    void deliver(const QByteArray &frame);
    // 任意线程调用：请求关闭该会话（服务器停止、重复登录、超时等）
    void requestClose(const QString &reason);

    QString name() const;
    void setName(const QString &name);
    QString peer() const;
    QString displayName() const; // 已登录返回昵称，否则返回地址

    QDateTime connectedAt() const { return m_connectedAt; }
    int messageCount() const { return m_messageCount; }
    void increaseMessageCount() { ++m_messageCount; }

signals:
    void frameReceived(ClientSession *self, const QJsonObject &object);
    void closed(ClientSession *self, const QString &reason);

private:
    void flushOutbox(); // 只在 socket 所属线程调用

    const qintptr m_descriptor;
    ChatServer *m_server = nullptr;
    QDateTime m_connectedAt;

    mutable QMutex m_mutex; // 保护 m_name / m_peer / m_socket / m_outbox
    QString m_name;
    QString m_peer;
    QQueue<QByteArray> m_outbox;
    QTcpSocket *m_socket = nullptr;
    bool m_closeRequested = false;
    QString m_closeReason;
    int m_messageCount = 0;
};

#endif // CLIENTSESSION_H
