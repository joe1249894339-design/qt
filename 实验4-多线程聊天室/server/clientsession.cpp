#include "clientsession.h"

#include "chatprotocol.h"
#include "chatserver.h"

#include <QEventLoop>
#include <QHostAddress>
#include <QJsonObject>
#include <QMutexLocker>
#include <QTcpSocket>
#include <QThread>

ClientSession::ClientSession(qintptr descriptor, ChatServer *server)
    : m_descriptor(descriptor)
    , m_server(server)
    , m_connectedAt(QDateTime::currentDateTime())
{
    // 生命周期由 ChatServer 在主线程用 deleteLater() 管理，
    // 不能让线程池在 run() 返回后自动 delete（此时信号可能还在排队）
    setAutoDelete(false);
}

ClientSession::~ClientSession() = default;

void ClientSession::run()
{
    QTcpSocket socket;
    if (!socket.setSocketDescriptor(m_descriptor)) {
        emit closed(this, QStringLiteral("socket 描述符初始化失败"));
        return;
    }

    {
        QMutexLocker locker(&m_mutex);
        m_socket = &socket;
        m_peer = QStringLiteral("%1:%2")
                     .arg(socket.peerAddress().toString())
                     .arg(socket.peerPort());
    }

    m_server->appendLog(
        QStringLiteral("INFO"),
        QStringLiteral("会话线程启动 %1，线程 0x%2")
            .arg(peer(), QString::number(quintptr(QThread::currentThreadId()), 16)));

    QEventLoop loop;
    QByteArray buffer;
    QString protocolError;

    QObject::connect(&socket, &QTcpSocket::readyRead, &socket, [&] {
        buffer.append(socket.readAll());
        QJsonObject object;
        QString error;
        while (chat::decodeFrame(buffer, object, &error)) {
            emit frameReceived(this, object);
        }
        if (!error.isEmpty()) {
            // 收到非法帧：不做猜测，直接断开，避免继续消费被污染的字节流
            protocolError = error;
            socket.abort();
        }
    });

    QObject::connect(&socket, &QTcpSocket::disconnected, &loop, [&] { loop.quit(); });

    // 进入事件循环前先清空一次待发队列（登录响应等情况可能已经排在队列里）
    flushOutbox();
    loop.exec();

    QString reason;
    {
        QMutexLocker locker(&m_mutex);
        m_socket = nullptr;
        m_outbox.clear();
        reason = m_closeReason;
    }
    if (reason.isEmpty()) {
        reason = protocolError.isEmpty() ? QStringLiteral("对端关闭连接") : protocolError;
    }

    m_server->appendLog(QStringLiteral("INFO"),
                        QStringLiteral("会话线程退出 %1：%2").arg(displayName(), reason));
    emit closed(this, reason);
}

void ClientSession::deliver(const QByteArray &frame)
{
    QTcpSocket *socket = nullptr;
    {
        QMutexLocker locker(&m_mutex);
        m_outbox.enqueue(frame);
        socket = m_socket;
    }
    // 唤醒工作线程把队列写出去；socket 为空说明 run() 还没建好或已结束，
    // 由 run() 开头的 flushOutbox() 兜底处理
    if (socket) {
        QMetaObject::invokeMethod(
            socket, [this] { flushOutbox(); }, Qt::QueuedConnection);
    }
}

void ClientSession::requestClose(const QString &reason)
{
    QTcpSocket *socket = nullptr;
    {
        QMutexLocker locker(&m_mutex);
        if (m_closeRequested)
            return;
        m_closeRequested = true;
        m_closeReason = reason;
        socket = m_socket;
    }
    if (socket) {
        QMetaObject::invokeMethod(
            socket,
            [socket] {
                socket->flush();
                socket->disconnectFromHost();
            },
            Qt::QueuedConnection);
    }
}

void ClientSession::flushOutbox()
{
    for (;;) {
        QByteArray frame;
        {
            QMutexLocker locker(&m_mutex);
            if (!m_socket || m_outbox.isEmpty())
                return;
            frame = m_outbox.dequeue();
        }

        // 信号量：限制同时向 socket 写数据的线程数。
        // 广播时所有会话线程会同时被唤醒，若无上限会在短时间内争抢内核缓冲。
        m_server->writeSlots()->acquire();
        {
            QMutexLocker locker(&m_mutex);
            if (!m_socket) {
                m_server->writeSlots()->release();
                return;
            }
            m_socket->write(frame);
            m_socket->flush();
        }
        m_server->writeSlots()->release();
    }
}

QString ClientSession::name() const
{
    QMutexLocker locker(&m_mutex);
    return m_name;
}

void ClientSession::setName(const QString &name)
{
    QMutexLocker locker(&m_mutex);
    m_name = name;
}

QString ClientSession::peer() const
{
    QMutexLocker locker(&m_mutex);
    return m_peer;
}

QString ClientSession::displayName() const
{
    QMutexLocker locker(&m_mutex);
    return m_name.isEmpty() ? m_peer : m_name;
}
