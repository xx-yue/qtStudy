#include "DatabaseManager.h"

#include <QCoreApplication>   // applicationDirPath(): 定位 exe 旁的 config.ini
#include <QFileInfo>          // 判断 config.ini 是否存在
#include <QSettings>          // 读取 config.ini ([database] 段)
#include <QSqlError>          // 数据库错误信息(连接失败时回传原因)
#include <QSqlQuery>          // 连接成功后执行 SET NAMES utf8mb4

namespace {

// ---- 内置默认连接参数: 没有 config.ini 时使用, 保证开发环境开箱即用 ----
constexpr const char *kDriverName   = "QMYSQL";
constexpr const char *kConnName     = "sms_connection";
constexpr const char *kHostName     = "127.0.0.1";
constexpr int         kPort         = 3306;
constexpr const char *kUserName     = "root";
constexpr const char *kPassword     = "o88o88";
constexpr const char *kDatabaseName = "sms_db";

/** 连接参数集合 (加载自 config.ini 或默认值) */
struct ConnParams {
    QString host;
    int port;
    QString user;
    QString password;
    QString dbName;
};

/**
 * @brief 加载连接参数: 优先读 exe 旁 config.ini 的 [database] 段,
 *        缺失的键回退默认值 (整份文件不存在则全部用默认值)
 * @return 连接参数
 */
ConnParams loadParams()
{
    ConnParams p{kHostName, kPort, kUserName, kPassword, kDatabaseName};

    const QString iniPath =
        QCoreApplication::applicationDirPath() + QStringLiteral("/config.ini");
    if (QFileInfo::exists(iniPath)) {
        QSettings ini(iniPath, QSettings::IniFormat);
        p.host     = ini.value(QStringLiteral("database/host"),     p.host).toString();
        p.port     = ini.value(QStringLiteral("database/port"),     p.port).toInt();
        p.user     = ini.value(QStringLiteral("database/user"),     p.user).toString();
        p.password = ini.value(QStringLiteral("database/password"), p.password).toString();
        p.dbName   = ini.value(QStringLiteral("database/database"), p.dbName).toString();
    }
    return p;
}

}  // namespace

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
 *
 * 连接参数来源: exe 旁 config.ini 的 [database] 段, 缺省回退内置默认值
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
                "未找到 MySQL 驱动(qsqlmysql.dll)，请检查程序目录 plugins/sqldrivers/");
        return false;
    }

    const ConnParams params = loadParams();

    m_db = QSqlDatabase::addDatabase(kDriverName, kConnName);
    m_db.setHostName(params.host);
    m_db.setPort(params.port);
    m_db.setUserName(params.user);
    m_db.setPassword(params.password);
    m_db.setDatabaseName(params.dbName);

    if (!m_db.open()) {
        if (error)
            *error = m_db.lastError().text();
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(kConnName);
        return false;
    }

    // 记录连接描述, 供状态栏展示
    m_desc = QStringLiteral("%1@%2:%3")
                 .arg(params.dbName, params.host).arg(params.port);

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

/**
 * @brief 获取连接描述文本 (状态栏展示用)
 * @return 如 "sms_db@127.0.0.1:3306"
 */
QString DatabaseManager::connectionDescription() const
{
    return m_desc;
}
