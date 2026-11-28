#pragma once

#include <QSqlDatabase>   // 成员 m_db 的类型, 保存并传递数据库连接
#include <QString>        // open() 的 error 出参 / 连接描述文本类型

/**
 * @brief 数据库连接管理器（单例）
 *
 * 职责：创建并维护唯一的 QMYSQL 连接。
 * 连接参数优先读取 exe 旁的 config.ini ([database] 段),
 * 配置文件不存在时回退内置默认值, 保证开发环境开箱即用。
 * 所有需要数据库的服务层通过 instance().database() 获取连接。
 */
class DatabaseManager
{
public:
    /// 获取全局唯一实例 (Meyers 单例)
    static DatabaseManager &instance();

    /// 打开数据库连接, 失败时返回 false 并通过 error 带回原因
    bool open(QString *error = nullptr);

    /// 获取当前连接（供 services 层使用）
    QSqlDatabase database() const;

    /// 连接描述文本, 如 "sms_db@127.0.0.1:3306" (状态栏展示用)
    QString connectionDescription() const;

    // 单例语义: 禁止拷贝与赋值
    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

private:
    DatabaseManager() = default;   ///< 私有构造: 只允许 instance() 创建
    QSqlDatabase m_db;             ///< 当前 MySQL 连接
    QString m_desc;                ///< 连接描述文本 (open 成功后填充)
};
