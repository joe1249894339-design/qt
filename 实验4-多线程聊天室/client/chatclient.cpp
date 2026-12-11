#include "chatclient.h"

#include "chatprotocol.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QTimer>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
{
    connect(&m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
    connect(&m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);
    connect(&m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    connect(&m_socket, &QTcpSocket::errorOccurred, this, &ChatClient::onSocketError);
}

QString ChatClient::serverAddress() const
{
    if (m_host.isEmpty())
        return QStringLiteral("-");
    return QStringLiteral("%1:%2").arg(m_host).arg(m_port);
}

bool ChatClient::isConnected() const
{
    return m_socket.state() == QAbstractSocket::ConnectedState;
}

void ChatClient::connectToServer(const QString &host, quint16 port, const QString &name)
{
    m_host = host;
    m_port = port;
    m_name = name;
    m_loggedIn = false;
    m_manualClose = false;
    m_buffer.clear();

    if (m_socket.state() != QAbstractSocket::UnconnectedState)
        m_socket.abort();

    emit logMessage(QStringLiteral("INFO"),
                    QStringLiteral("正在连接 %1:%2，昵称 %3").arg(host).arg(port).arg(name));
    m_socket.connectToHost(host, port);

    // 连接超时保护：5 秒内没有连上就主动放弃，避免界面一直显示“连接中”
    QTimer::singleShot(5000, this, [this, host, port] {
        if (m_socket.state() != QAbstractSocket::ConnectedState) {
            m_socket.abort();
            emit connectionFailed(
                QStringLiteral("连接 %1:%2 超时，请确认服务器已启动且地址、端口正确").arg(host).arg(port));
        }
    });
}

void ChatClient::disconnectFromServer()
{
    m_manualClose = true;
    if (m_socket.state() != QAbstractSocket::UnconnectedState) {
        if (m_loggedIn)
            sendFrame(QJsonObject{{QStringLiteral("type"), QString::fromLatin1(chat::type::Logout)}});
        m_socket.flush();
        m_socket.disconnectFromHost();
    }
    m_loggedIn = false;
}

void ChatClient::onConnected()
{
    emit connectedToHost();
    emit logMessage(QStringLiteral("INFO"), QStringLiteral("已建立 TCP 连接，正在登录"));
    sendFrame(chat::makeLogin(m_name));
}

void ChatClient::onDisconnected()
{
    const bool wasLoggedIn = m_loggedIn;
    m_loggedIn = false;
    m_buffer.clear();

    if (m_manualClose) {
        emit logMessage(QStringLiteral("INFO"), QStringLiteral("已主动断开连接"));
        m_manualClose = false;
        emit disconnected(QStringLiteral("已断开连接"));
        return;
    }

    const QString reason = QStringLiteral("与服务器的连接已断开");
    emit logMessage(QStringLiteral("WARN"), reason);
    emit disconnected(wasLoggedIn ? reason : QStringLiteral("连接失败或已被服务器关闭"));
}

void ChatClient::onSocketError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error)
    if (m_socket.state() == QAbstractSocket::ConnectedState)
        return; // 已连上之后的错误交给 disconnected 处理，避免重复提示

    emit logMessage(QStringLiteral("ERROR"), m_socket.errorString());
    emit connectionFailed(QStringLiteral("无法连接 %1：%2").arg(serverAddress(), m_socket.errorString()));
}

void ChatClient::onReadyRead()
{
    m_buffer.append(m_socket.readAll());

    QJsonObject object;
    QString error;
    while (chat::decodeFrame(m_buffer, object, &error))
        handleFrame(object);

    if (!error.isEmpty()) {
        emit logMessage(QStringLiteral("ERROR"), error);
        m_socket.abort();
    }
}

void ChatClient::handleFrame(const QJsonObject &object)
{
    const QString type = object.value(QStringLiteral("type")).toString();

    if (type == QLatin1String(chat::type::LoginOk)) {
        m_loggedIn = true;
        emit loginSucceeded(object.value(QStringLiteral("name")).toString());
        emit logMessage(QStringLiteral("INFO"), QStringLiteral("登录成功"));
    } else if (type == QLatin1String(chat::type::LoginFail)) {
        emit loginFailed(object.value(QStringLiteral("reason")).toString());
        m_socket.abort();
    } else if (type == QLatin1String(chat::type::UserList)) {
        QStringList users;
        const QJsonArray array = object.value(QStringLiteral("users")).toArray();
        users.reserve(array.size());
        for (const QJsonValue &value : array)
            users.append(value.toString());
        emit userListChanged(users);
    } else if (type == QLatin1String(chat::type::Chat)) {
        emit chatMessage(object.value(QStringLiteral("from")).toString(),
                         object.value(QStringLiteral("text")).toString(),
                         object.value(QStringLiteral("time")).toString());
    } else if (type == QLatin1String(chat::type::PrivateMsg)) {
        emit privateMessage(object.value(QStringLiteral("from")).toString(),
                            object.value(QStringLiteral("to")).toString(),
                            object.value(QStringLiteral("text")).toString(),
                            object.value(QStringLiteral("time")).toString());
    } else if (type == QLatin1String(chat::type::System)) {
        emit systemMessage(object.value(QStringLiteral("text")).toString(),
                           object.value(QStringLiteral("time")).toString());
    }
}

void ChatClient::sendChat(const QString &text)
{
    if (!m_loggedIn || text.trimmed().isEmpty())
        return;
    sendFrame(chat::makeChat(m_name, text.trimmed(), chat::timestamp()));
    emit logMessage(QStringLiteral("INFO"), QStringLiteral("发送广播消息：%1").arg(text.trimmed()));
}

void ChatClient::sendPrivateMessage(const QString &to, const QString &text)
{
    if (!m_loggedIn || to.isEmpty() || text.trimmed().isEmpty())
        return;
    sendFrame(chat::makePrivate(m_name, to, text.trimmed(), chat::timestamp()));
    emit logMessage(QStringLiteral("INFO"),
                    QStringLiteral("发送私聊消息给 %1：%2").arg(to, text.trimmed()));
}

void ChatClient::sendFrame(const QJsonObject &object)
{
    if (m_socket.state() != QAbstractSocket::ConnectedState)
        return;
    m_socket.write(chat::encodeFrame(object));
    m_socket.flush();
}
