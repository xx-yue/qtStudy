#include "DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>

namespace {
constexpr const char *kDriverName   = "QMYSQL";
constexpr const char *kConnName     = "sms_connection";
constexpr const char *kHostName     = "127.0.0.1";
constexpr int         kPort         = 3306;
constexpr const char *kUserName     = "root";
constexpr const char *kPassword     = "o88o88";
constexpr const char *kDatabaseName = "sms_db";
}

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager inst;
    return inst;
}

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

QSqlDatabase DatabaseManager::database() const
{
    return m_db;
}
