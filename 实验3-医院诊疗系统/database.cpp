#include "database.h"
#include "appinfo.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QObject>
#include <QtGlobal>

Database &Database::instance()
{
    static Database inst;
    return inst;
}

QSqlDatabase Database::database() const
{
    return m_db;
}

QString Database::connectionFailureText(const QString &error)
{
    return QObject::tr(
               "无法连接到 MySQL 数据库，程序即将退出。\n\n"
               "错误信息：%1\n\n"
               "请依次检查：\n"
               "1. MySQL 服务是否已启动（默认端口 3306）；\n"
               "2. db/clinic.sql 是否已经在 Navicat 中执行；\n"
               "3. appinfo.h 中的主机、端口、库名、账号密码是否正确。")
        .arg(error);
}

bool Database::connect(QString *errorString)
{
    if (m_db.isOpen())
        return true;

    // 允许用环境变量覆盖配置，方便在不同机器/不同端口上演示
    const QString host = qEnvironmentVariable("CLINIC_DB_HOST", DB_HOST);
    const int     port = qEnvironmentVariableIntValue("CLINIC_DB_PORT") > 0
                             ? qEnvironmentVariableIntValue("CLINIC_DB_PORT")
                             : DB_PORT;
    const QString name = qEnvironmentVariable("CLINIC_DB_NAME", DB_NAME);
    const QString user = qEnvironmentVariable("CLINIC_DB_USER", DB_USER);
    const QString pwd  = qEnvironmentVariable("CLINIC_DB_PWD",  DB_PWD);

    // 1. 指定驱动并建立连接（连接名固定，避免重复注册）
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QMYSQL"))) {
        m_lastError = QObject::tr("未找到 QMYSQL 驱动插件（qsqlmysql.dll），"
                                  "请确认 Qt 的 sqldrivers 插件目录中存在该驱动。");
        if (errorString)
            *errorString = m_lastError;
        return false;
    }

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QMYSQL"),
                                     QStringLiteral("clinic_connection"));
    m_db.setHostName(host);
    m_db.setPort(port);
    m_db.setDatabaseName(name);
    m_db.setUserName(user);
    m_db.setPassword(pwd);
    m_db.setConnectOptions(QStringLiteral("MYSQL_OPT_RECONNECT=1"));

    // 2. 打开连接
    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        if (errorString)
            *errorString = m_lastError;
        return false;
    }

    // 3. 统一字符集，避免中文乱码
    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral("SET NAMES utf8mb4"))) {
        m_lastError = query.lastError().text();
        if (errorString)
            *errorString = m_lastError;
    }
    return true;
}
