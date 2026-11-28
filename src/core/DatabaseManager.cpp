#include "DatabaseManager.h"

#include <QSqlError>    // 数据库错误信息(连接失败时回传原因)
#include <QSqlQuery>    // 连接成功后执行 SET NAMES utf8mb4

namespace {
// ---- 连接参数集中管理, 修改数据库配置只改这里 ----
constexpr const char *kDriverName   = "QMYSQL";
constexpr const char *kConnName     = "sms_connection";
constexpr const char *kHostName     = "127.0.0.1";
constexpr int         kPort         = 3306;
constexpr const char *kUserName     = "root";
constexpr const char *kPassword     = "o88o88";
constexpr const char *kDatabaseName = "sms_db";
}

/**
 * @brief 获取全局唯一实例 (Meyers 单例, 线程安全)
 * @return DatabaseManager 单例引用
 */
DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager inst;
    return inst;
}

/**
 * @brief 打开数据库连接 (已连接时幂等返回 true)
 * @param error 非空时带回失败原因(驱动缺失/连接失败)
 * @return 是否连接成功
 */
bool DatabaseManager::open(QString *error)
{
    if (m_db.isValid() && m_db.isOpen())
        return true;

    // 驱动是否存在（Qt 开源版默认不带 QMYSQL，需要单独编译 qsqlmysql.dll）
    if (!QSqlDatabase::isDriverAvailable(kDriverName)) {
        if (error)
            *error = QStringLiteral(
                "未找到 MySQL 驱动(qsqlmysql.dll)，请检查 Qt 插件目录 plugins/sqldrivers/");
        return false;
    }

    m_db = QSqlDatabase::addDatabase(kDriverName, kConnName);
    m_db.setHostName(kHostName);
    m_db.setPort(kPort);
    m_db.setUserName(kUserName);
    m_db.setPassword(kPassword);
    m_db.setDatabaseName(kDatabaseName);

    if (!m_db.open()) {
        if (error)
            *error = m_db.lastError().text();
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(kConnName);
        return false;
    }

    // 中文数据必须用 utf8mb4 交互
    QSqlQuery("SET NAMES utf8mb4", m_db);
    return true;
}

/**
 * @brief 获取当前连接 (供 services 层的所有查询使用)
 * @return QSqlDatabase 连接对象
 */
QSqlDatabase DatabaseManager::database() const
{
    return m_db;
}
