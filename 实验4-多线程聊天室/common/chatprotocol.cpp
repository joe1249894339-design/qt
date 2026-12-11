#include "chatprotocol.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QtEndian>

namespace chat {

QByteArray encodeFrame(const QJsonObject &obj)
{
    const QByteArray payload = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    QByteArray frame;
    frame.resize(int(sizeof(quint32)));
    qToBigEndian<quint32>(quint32(payload.size()), reinterpret_cast<uchar *>(frame.data()));
    frame.append(payload);
    return frame;
}

bool decodeFrame(QByteArray &buffer, QJsonObject &out, QString *error)
{
    if (error)
        error->clear();
    if (buffer.size() < int(sizeof(quint32)))
        return false;

    const quint32 length =
        qFromBigEndian<quint32>(reinterpret_cast<const uchar *>(buffer.constData()));
    if (length == 0 || length > kMaxFrameBytes) {
        if (error)
            *error = QStringLiteral("非法的帧长度：%1").arg(length);
        buffer.clear();
        return false;
    }
    if (quint32(buffer.size()) < quint32(sizeof(quint32)) + length)
        return false; // 半帧：等下一次 readyRead

    const QByteArray payload = buffer.mid(int(sizeof(quint32)), int(length));
    buffer.remove(0, int(sizeof(quint32)) + int(length));

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error)
            *error = QStringLiteral("JSON 解析失败：%1").arg(parseError.errorString());
        return false;
    }
    out = doc.object();
    return true;
}

QJsonObject makeLogin(const QString &name)
{
    return QJsonObject{{QStringLiteral("type"), QString::fromLatin1(type::Login)},
                       {QStringLiteral("name"), name}};
}

QJsonObject makeLoginOk(const QString &name)
{
    return QJsonObject{{QStringLiteral("type"), QString::fromLatin1(type::LoginOk)},
                       {QStringLiteral("name"), name},
                       {QStringLiteral("time"), timestamp()}};
}

QJsonObject makeLoginFail(const QString &reason)
{
    return QJsonObject{{QStringLiteral("type"), QString::fromLatin1(type::LoginFail)},
                       {QStringLiteral("reason"), reason}};
}

QJsonObject makeChat(const QString &from, const QString &text, const QString &time)
{
    return QJsonObject{{QStringLiteral("type"), QString::fromLatin1(type::Chat)},
                       {QStringLiteral("from"), from},
                       {QStringLiteral("text"), text},
                       {QStringLiteral("time"), time}};
}

QJsonObject makePrivate(const QString &from, const QString &to, const QString &text,
                        const QString &time)
{
    return QJsonObject{{QStringLiteral("type"), QString::fromLatin1(type::PrivateMsg)},
                       {QStringLiteral("from"), from},
                       {QStringLiteral("to"), to},
                       {QStringLiteral("text"), text},
                       {QStringLiteral("time"), time}};
}

QJsonObject makeUserList(const QStringList &users)
{
    QJsonArray array;
    for (const QString &name : users)
        array.append(name);
    return QJsonObject{{QStringLiteral("type"), QString::fromLatin1(type::UserList)},
                       {QStringLiteral("users"), array},
                       {QStringLiteral("count"), array.size()}};
}

QJsonObject makeSystem(const QString &text, const QString &time)
{
    return QJsonObject{{QStringLiteral("type"), QString::fromLatin1(type::System)},
                       {QStringLiteral("text"), text},
                       {QStringLiteral("time"), time}};
}

QJsonObject makePong()
{
    return QJsonObject{{QStringLiteral("type"), QString::fromLatin1(type::Pong)}};
}

QString timestamp()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss"));
}

QString fullTimestamp()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd hh:mm:ss.zzz"));
}

} // namespace chat
