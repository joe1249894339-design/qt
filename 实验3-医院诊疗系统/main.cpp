#include "database.h"
#include "logindialog.h"
#include "mainwindow.h"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QLibraryInfo>
#include <QMessageBox>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ClinicSystem"));
    app.setOrganizationName(QStringLiteral("DGUT"));

    // 加载 Qt 自带的中文翻译，让标准对话框按钮显示为“是/否/确定”
    QTranslator qtTranslator;
    const QString transPath = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    if (!qtTranslator.load(QStringLiteral("qtbase_zh_CN"), transPath)
        && !qtTranslator.load(QStringLiteral("qt_zh_CN"), transPath)) {
        // 没有翻译文件时不影响程序运行，仅按钮显示英文
    }
    app.installTranslator(&qtTranslator);

    // 统一设置界面字体，避免不同系统下字体过小
    QFont font(QStringLiteral("Microsoft YaHei"), 10);
    app.setFont(font);

    // 加载全局样式表
    QFile qss(QStringLiteral(":/style.qss"));
    if (qss.open(QIODevice::ReadOnly | QIODevice::Text))
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));
    qss.close();

    // 1. 启动时先连接数据库，失败给出明确提示后退出
    QString error;
    if (!Database::instance().connect(&error)) {
        QMessageBox::critical(nullptr, QObject::tr("数据库连接失败"),
                              Database::connectionFailureText(error));
        return 1;
    }

    // 2. 登录校验
    LoginDialog login;
    if (login.exec() != QDialog::Accepted)
        return 0;

    // 3. 进入主界面
    MainWindow window(login.userName(), login.fullName());
    window.show();

    return app.exec();
}
