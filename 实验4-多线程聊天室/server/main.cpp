#include "serverwindow.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QFile>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Qt 多线程聊天室 · 服务端"));
    QApplication::setOrganizationName(QStringLiteral("DGUT"));

    QFile qss(QStringLiteral(":/style.qss"));
    if (qss.open(QIODevice::ReadOnly))
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("基于 QTcpServer + QThreadPool 的多用户聊天室服务端"));
    parser.addHelpOption();
    QCommandLineOption portOption({QStringLiteral("p"), QStringLiteral("port")},
                                  QStringLiteral("监听端口"), QStringLiteral("port"),
                                  QStringLiteral("8899"));
    QCommandLineOption threadOption({QStringLiteral("t"), QStringLiteral("threads")},
                                    QStringLiteral("线程池最大线程数"), QStringLiteral("n"),
                                    QStringLiteral("16"));
    QCommandLineOption autoOption(QStringLiteral("auto-start"),
                                  QStringLiteral("启动后立即开始监听（用于测试脚本）"));
    parser.addOptions({portOption, threadOption, autoOption});
    parser.process(app);

    ServerWindow window;
    window.show();

    if (parser.isSet(autoOption)) {
        const quint16 port = quint16(parser.value(portOption).toUInt());
        window.startListening(port, parser.value(threadOption).toInt());
    }

    return app.exec();
}
