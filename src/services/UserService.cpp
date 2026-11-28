#include "UserService.h"

#include <QCryptographicHash>   // 明文密码做 SHA256 加密
#include <QSqlQuery>            // 执行登录查询语句
#include <QSqlError>            // 查询失败时回传数据库错误
#include <QVariant>             // 读取查询结果的字段值

#include "core/DatabaseManager.h"   // 获取全局数据库连接

/**
 * @brief 登录校验: 按 SHA256(明文) 比对 sys_user.password
 * @param username 登录名
 * @param password 用户输入的明文密码
 * @param out      登录成功时回填用户信息
 * @param error    失败原因
 * @return 登录是否成功
 */
bool UserService::login(const QString &username, const QString &password,
                        User *out, QString *error)
{
    // 数据库存的是 SHA256 十六进制，与 QCryptographicHash::Sha256 一致
    const QString hashed =
        QString::fromLatin1(QCryptographicHash::hash(
            password.toUtf8(), QCryptographicHash::Sha256).toHex());

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral(
        "SELECT id, username, password, real_name, role, ref_id, status "
        "FROM sys_user WHERE username = ?"));
    query.addBindValue(username);

    if (!query.exec()) {
        if (error)
            *error = QStringLiteral("查询失败: ") + query.lastError().text();
        return false;
    }

    if (!query.next()) {
        if (error)
            *error = QStringLiteral("用户不存在");
        return false;
    }

    // 列索引: 0=id 1=username 2=password 3=real_name 4=role 5=ref_id 6=status
    if (query.value(2).toString() != hashed) {
        if (error)
            *error = QStringLiteral("密码错误");
        return false;
    }

    if (query.value(6).toInt() != 1) {
        if (error)
            *error = QStringLiteral("账号已被禁用，请联系管理员");
        return false;
    }

    if (out) {
        out->id        = query.value(0).toInt();
        out->username  = query.value(1).toString();
        out->realName  = query.value(3).toString();
        out->role      = query.value(4).toString();
        out->refId     = query.value(5).toInt();
    }
    return true;
}
