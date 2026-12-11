#include "chatserver.h"

#include "chatprotocol.h"
#include "clientsession.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QRegularExpression>
#include <QTcpSocket>
#include <QThread>
#include <QTimer>

SessionServer::SessionServer(QObject *parent)
    : QTcpServer(parent)
{
}

void SessionServer::incomingConnection(qintptr socketDescriptor)
{
    if (m_adopter) {
        m_adopter(socketDescriptor);
    } else {
        QTcpSocket socket;
        socket.setSocketDescriptor(socketDescriptor);
        socket.abort();
    }
}

ChatServer::ChatServer(QObject *parent)
    : QObject(parent)
{
}

ChatServer::~ChatServer()
{
    if (m_tcp && m_tcp->isListening())
        stop();
    closeLogFile();
}

bool ChatServer::start(quint16 port, int maxThreads)
{
    if (isListening())
        return true;

    if (!m_tcp) {
        m_tcp = new SessionServer(this);
        m_tcp->setAdopter([this](qintptr descriptor) { adoptDescriptor(descriptor); });
    }

    m_pool.setMaxThreadCount(qMax(2, maxThreads));
    openLogFile();

    if (!m_tcp->listen(QHostAddress::AnyIPv4, port)) {
        appendLog(QStringLiteral("ERROR"),
                  QStringLiteral("监听端口 %1 失败：%2").arg(port).arg(m_tcp->errorString()));
        emit stateChanged(false, QStringLiteral("启动失败：%1").arg(m_tcp->errorString()));
        return false;
    }

    m_port = port;
    appendLog(QStringLiteral("INFO"),
              QStringLiteral("服务器启动，监听 0.0.0.0:%1，线程池上限 %2")
                  .arg(port)
                  .arg(m_pool.maxThreadCount()));
    emit stateChanged(true, QStringLiteral("监听中 0.0.0.0:%1").arg(port));
    return true;
}

void ChatServer::stop()
{
    if (!m_tcp || !m_tcp->isListening()) {
        emit stateChanged(false, QStringLiteral("已停止"));
        return;
    }

    m_tcp->close();
    appendLog(QStringLiteral("INFO"), QStringLiteral("服务器停止监听，开始关闭在线会话"));

    const QSet<ClientSession *> sessions = m_sessions;
    for (ClientSession *session : sessions)
        session->requestClose(QStringLiteral("服务器停止服务"));

    // 等工作线程退出事件循环；超时也不强杀，剩下的会话在关闭 socket 后会自行结束
    m_pool.waitForDone(3000);

    for (ClientSession *session : sessions) {
        if (m_sessions.contains(session))
            detachSession(session, QStringLiteral("服务器停止服务"));
    }

    appendLog(QStringLiteral("INFO"), QStringLiteral("服务器已停止"));
    emit stateChanged(false, QStringLiteral("已停止"));
    closeLogFile();
}

bool ChatServer::isListening() const
{
    return m_tcp && m_tcp->isListening();
}

QStringList ChatServer::onlineUsers() const
{
    QStringList names = m_users.keys();
    names.sort(Qt::CaseInsensitive);
    return names;
}

QVector<ChatServer::UserInfo> ChatServer::userInfos() const
{
    QVector<UserInfo> infos;
    infos.reserve(m_users.size());
    const QStringList names = onlineUsers();
    for (const QString &name : names) {
        ClientSession *session = m_users.value(name, nullptr);
        if (!session)
            continue;
        UserInfo info;
        info.name = name;
        info.peer = session->peer();
        info.connectedAt = session->connectedAt();
        info.messages = session->messageCount();
        infos.append(info);
    }
    return infos;
}

void ChatServer::appendLog(const QString &level, const QString &text)
{
    const QString line = QStringLiteral("[%1][T:0x%2][%3] %4")
                             .arg(chat::fullTimestamp(),
                                  QString::number(quintptr(QThread::currentThreadId()), 16),
                                  level,
                                  text);
    {
        QMutexLocker locker(&m_logMutex);
        if (m_logFile && m_logFile->isOpen()) {
            m_logFile->write(line.toUtf8());
            m_logFile->write("\r\n");
            m_logFile->flush();
        }
    }
    emit logLine(level, line);
}

void ChatServer::adoptDescriptor(qintptr descriptor)
{
    auto *session = new ClientSession(descriptor, this);
    m_sessions.insert(session);
    connect(session, &ClientSession::frameReceived, this, &ChatServer::onFrame);
    connect(session, &ClientSession::closed, this, &ChatServer::onSessionClosed);

    appendLog(QStringLiteral("INFO"),
              QStringLiteral("接受新连接，描述符 %1，交给线程池（活跃线程 %2/%3）")
                  .arg(descriptor)
                  .arg(m_pool.activeThreadCount())
                  .arg(m_pool.maxThreadCount()));
    m_pool.start(session);
}

void ChatServer::onFrame(ClientSession *session, const QJsonObject &object)
{
    const QString type = object.value(QStringLiteral("type")).toString();
    if (type == QLatin1String(chat::type::Login)) {
        handleLogin(session, object);
    } else if (type == QLatin1String(chat::type::Chat)) {
        handleChat(session, object);
    } else if (type == QLatin1String(chat::type::PrivateMsg)) {
        handlePrivate(session, object);
    } else if (type == QLatin1String(chat::type::Logout)) {
        session->requestClose(QStringLiteral("客户端主动退出"));
    } else if (type == QLatin1String(chat::type::Pong)) {
        // 心跳应答，本版本只用于保活，不额外处理
    } else {
        appendLog(QStringLiteral("WARN"),
                  QStringLiteral("收到无法识别的消息类型：%1（来自 %2）")
                      .arg(type, session->displayName()));
    }
}

void ChatServer::onSessionClosed(ClientSession *session, const QString &reason)
{
    detachSession(session, reason);
}

void ChatServer::handleLogin(ClientSession *session, const QJsonObject &object)
{
    if (!session->name().isEmpty()) {
        send(session, chat::makeLoginFail(QStringLiteral("该连接已经登录")));
        return;
    }

    QString name = object.value(QStringLiteral("name")).toString().trimmed();
    name.replace(QRegularExpression(QStringLiteral("\\s+")), QStringLiteral("_"));

    if (name.isEmpty() || name.size() > 16) {
        send(session, chat::makeLoginFail(QStringLiteral("昵称不能为空且不超过 16 个字符")));
        appendLog(QStringLiteral("WARN"),
                  QStringLiteral("登录被拒绝：昵称非法（%1）").arg(session->peer()));
        return;
    }
    if (m_users.contains(name)) {
        send(session, chat::makeLoginFail(QStringLiteral("昵称“%1”已被占用").arg(name)));
        appendLog(QStringLiteral("WARN"),
                  QStringLiteral("登录被拒绝：昵称 %1 已被占用（%2）").arg(name, session->peer()));
        return;
    }

    session->setName(name);
    m_users.insert(name, session);

    send(session, chat::makeLoginOk(name));
    broadcastUserList();
    broadcast(chat::makeSystem(QStringLiteral("%1 加入聊天室，当前在线 %2 人")
                                   .arg(name)
                                   .arg(m_users.size()),
                               chat::timestamp()),
              session);

    appendLog(QStringLiteral("INFO"),
              QStringLiteral("用户 %1 登录成功（%2），当前在线 %3 人")
                  .arg(name, session->peer())
                  .arg(m_users.size()));
}

void ChatServer::handleChat(ClientSession *session, const QJsonObject &object)
{
    const QString from = session->name();
    if (from.isEmpty()) {
        send(session, chat::makeSystem(QStringLiteral("请先登录再发送消息"), chat::timestamp()));
        return;
    }

    QString text = object.value(QStringLiteral("text")).toString().trimmed();
    if (text.isEmpty())
        return;
    if (text.size() > 2000)
        text = text.left(2000);

    session->increaseMessageCount();
    broadcast(chat::makeChat(from, text, chat::timestamp()));
    appendLog(QStringLiteral("INFO"),
              QStringLiteral("广播 %1 -> 全部 %2 人：%3").arg(from).arg(m_sessions.size()).arg(text));
}

void ChatServer::handlePrivate(ClientSession *session, const QJsonObject &object)
{
    const QString from = session->name();
    if (from.isEmpty()) {
        send(session, chat::makeSystem(QStringLiteral("请先登录再发送消息"), chat::timestamp()));
        return;
    }

    const QString to = object.value(QStringLiteral("to")).toString();
    QString text = object.value(QStringLiteral("text")).toString().trimmed();
    if (to.isEmpty() || text.isEmpty())
        return;
    if (text.size() > 2000)
        text = text.left(2000);
    if (to == from) {
        send(session, chat::makeSystem(QStringLiteral("不能给自己发私聊"), chat::timestamp()));
        return;
    }

    ClientSession *receiver = m_users.value(to, nullptr);
    if (!receiver) {
        send(session, chat::makeSystem(QStringLiteral("用户“%1”不在线，私聊未送达").arg(to),
                                       chat::timestamp()));
        appendLog(QStringLiteral("WARN"),
                  QStringLiteral("私聊失败：%1 -> %2，目标不在线").arg(from, to));
        return;
    }

    const QJsonObject frame = chat::makePrivate(from, to, text, chat::timestamp());
    send(receiver, frame);
    send(session, frame); // 回显给发送方，避免客户端本地插入造成顺序错乱
    session->increaseMessageCount();
    appendLog(QStringLiteral("INFO"),
              QStringLiteral("私聊 %1 -> %2：%3").arg(from, to, text));
}

void ChatServer::send(ClientSession *session, const QJsonObject &object)
{
    session->deliver(chat::encodeFrame(object));
}

void ChatServer::broadcast(const QJsonObject &object, ClientSession *except)
{
    const QByteArray frame = chat::encodeFrame(object);
    const auto sessions = m_sessions;
    for (ClientSession *session : sessions) {
        if (session != except)
            session->deliver(frame);
    }
}

void ChatServer::broadcastUserList()
{
    const QStringList users = onlineUsers();
    const QJsonObject frame = chat::makeUserList(users);
    broadcast(frame);
    emit usersChanged(users);
}

void ChatServer::detachSession(ClientSession *session, const QString &reason)
{
    if (!session || !m_sessions.contains(session))
        return;

    m_sessions.remove(session);
    const QString name = session->name();
    if (!name.isEmpty() && m_users.value(name) == session)
        m_users.remove(name);

    if (name.isEmpty()) {
        appendLog(QStringLiteral("INFO"),
                  QStringLiteral("未登录连接断开（%1），当前在线 %2 人").arg(reason).arg(m_users.size()));
    } else {
        appendLog(QStringLiteral("INFO"),
                  QStringLiteral("%1 离开聊天室（%2），当前在线 %3 人")
                      .arg(name, reason)
                      .arg(m_users.size()));
    }

    session->deleteLater();
    broadcastUserList();
    if (!name.isEmpty()) {
        broadcast(chat::makeSystem(QStringLiteral("%1 离开了聊天室，当前在线 %2 人")
                                       .arg(name)
                                       .arg(m_users.size()),
                                   chat::timestamp()));
    }
}

void ChatServer::openLogFile()
{
    closeLogFile();

    const QDir dir(QCoreApplication::applicationDirPath() + QStringLiteral("/logs"));
    if (!dir.exists())
        QDir().mkpath(dir.absolutePath());

    m_logPath = dir.filePath(
        QStringLiteral("server-%1.log")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-hhmmss"))));

    m_logFile = new QFile(m_logPath);
    {
        QMutexLocker locker(&m_logMutex);
        if (m_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            m_logFile->write("\xEF\xBB\xBF");
        }
    }
    emit logFileOpened(m_logPath);
    appendLog(QStringLiteral("INFO"), QStringLiteral("日志文件：%1").arg(m_logPath));
}

void ChatServer::closeLogFile()
{
    QMutexLocker locker(&m_logMutex);
    if (m_logFile) {
        if (m_logFile->isOpen())
            m_logFile->close();
        delete m_logFile;
        m_logFile = nullptr;
    }
}
