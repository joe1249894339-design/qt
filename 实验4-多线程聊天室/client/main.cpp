#include "clientwindow.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QFile>
#include <QStringList>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Qt 多线程聊天室 · 客户端"));
    QApplication::setOrganizationName(QStringLiteral("DGUT"));

    QFile qss(QStringLiteral(":/style.qss"));
    if (qss.open(QIODevice::ReadOnly))
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("基于 QTcpSocket 的聊天室客户端"));
    parser.addHelpOption();
    QCommandLineOption hostOption({QStringLiteral("H"), QStringLiteral("host")},
                                  QStringLiteral("服务器地址"), QStringLiteral("host"),
                                  QStringLiteral("127.0.0.1"));
    QCommandLineOption portOption({QStringLiteral("p"), QStringLiteral("port")},
                                  QStringLiteral("服务器端口"), QStringLiteral("port"),
                                  QStringLiteral("8899"));
    QCommandLineOption nameOption({QStringLiteral("n"), QStringLiteral("name")},
                                  QStringLiteral("登录昵称"), QStringLiteral("name"),
                                  QStringLiteral("guest"));
    QCommandLineOption autoOption(QStringLiteral("auto-connect"),
                                  QStringLiteral("启动后自动连接（测试用）"));
    QCommandLineOption sendOption(QStringLiteral("send"),
                                  QStringLiteral("登录后自动发送一条消息，可重复使用；"
                                                 "以 @昵称 开头表示私聊（测试用）"),
                                  QStringLiteral("text"));
    parser.addOptions({hostOption, portOption, nameOption, autoOption, sendOption});
    parser.process(app);

    ClientWindow window;
    window.show();

    window.queueAutoSend(parser.values(sendOption));
    if (parser.isSet(autoOption)) {
        window.autoConnect(parser.value(hostOption),
                           quint16(parser.value(portOption).toUInt()),
                           parser.value(nameOption));
    }

    return app.exec();
}
