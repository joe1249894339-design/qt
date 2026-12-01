#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QString>

/**
 * @brief 数据库访问单例
 *
 * 整个程序只创建一个 QSqlDatabase 连接，各界面通过 instance().database()
 * 取同一个连接使用，避免重复 addDatabase 造成连接重名。
 */
class Database
{
public:
    static Database &instance();

    /// 建立到 MySQL 的连接；失败时把错误信息写入 errorString 并返回 false
    bool connect(QString *errorString = nullptr);

    /// 取得当前连接（未连接时 isOpen() 为 false）
    QSqlDatabase database() const;

    /// 最近一次连接错误信息
    QString lastError() const { return m_lastError; }

    /// 连接是否可用
    bool isOpen() const { return m_db.isOpen(); }

    /// 连接失败时统一使用的提示文案
    static QString connectionFailureText(const QString &error);

private:
    Database() = default;
    ~Database() = default;
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    QSqlDatabase m_db;
    QString      m_lastError;
};

#endif // DATABASE_H
