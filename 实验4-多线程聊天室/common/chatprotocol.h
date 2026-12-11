#ifndef CHATPROTOCOL_H
#define CHATPROTOCOL_H

#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

/**
 * 聊天室应用层协议。
 *
 * 帧格式：4 字节大端长度前缀 + UTF-8 的 JSON 对象。
 * 使用长度前缀而不是换行分隔，原因有两点：
 *   1) JSON 文本可能包含换行，按行切分会破坏消息内容；
 *   2) TCP 是字节流，一次 readyRead 可能只到达半帧，也可能一次到达多帧，
 *      有了长度字段就能精确判断“还需要多少字节”。
 */
namespace chat {

// 单帧上限（1 MiB），用于防御异常或恶意的长度字段导致的超大内存分配
constexpr quint32 kMaxFrameBytes = 1u << 20;

namespace type {
inline const char *Login = "login";
inline const char *LoginOk = "login_ok";
inline const char *LoginFail = "login_fail";
inline const char *Chat = "chat";
inline const char *PrivateMsg = "private";
inline const char *UserList = "userlist";
inline const char *System = "system";
inline const char *Logout = "logout";
inline const char *Pong = "pong";
} // namespace type

// 组帧：QJsonObject -> 长度前缀 + JSON
QByteArray encodeFrame(const QJsonObject &obj);

// 拆帧：从缓冲区头部取出一整帧，成功返回 true 并把该帧移出缓冲区。
// error 非空表示遇到非法帧（长度越界或 JSON 解析失败），此时缓冲区已被清空。
bool decodeFrame(QByteArray &buffer, QJsonObject &out, QString *error = nullptr);

QJsonObject makeLogin(const QString &name);
QJsonObject makeLoginOk(const QString &name);
QJsonObject makeLoginFail(const QString &reason);
QJsonObject makeChat(const QString &from, const QString &text, const QString &time);
QJsonObject makePrivate(const QString &from, const QString &to, const QString &text,
                        const QString &time);
QJsonObject makeUserList(const QStringList &users);
QJsonObject makeSystem(const QString &text, const QString &time);
QJsonObject makePong();

QString timestamp();     // hh:mm:ss
QString fullTimestamp(); // yyyy-MM-dd hh:mm:ss.zzz

} // namespace chat

#endif // CHATPROTOCOL_H
