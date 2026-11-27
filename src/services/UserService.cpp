#include "UserService.h"

#include <QCryptographicHash>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

#include "core/DatabaseManager.h"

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
