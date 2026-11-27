#pragma once

#include <QSqlDatabase>
#include <QString>

/**
 * @brief 数据库连接管理器（单例）
 *
 * 职责：创建并维护唯一的 QMYSQL 连接。
 * 所有需要数据库的服务层通过 instance().database() 获取连接。
 */
class DatabaseManager
{
public:
    static DatabaseManager &instance();

    /// 打开数据库连接，失败时返回 false 并通过 error 带回原因
    bool open(QString *error = nullptr);

    /// 获取当前连接（供 services 层使用）
    QSqlDatabase database() const;

    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

private:
    DatabaseManager() = default;
    QSqlDatabase m_db;
};
