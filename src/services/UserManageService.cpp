#include "UserManageService.h"

#include <QCryptographicHash>   // 密码明文 SHA256 加密
#include <QSqlDatabase>         // 取连接对象传给 QSqlQuery
#include <QSqlQuery>            // 执行查询/增删改语句
#include <QSqlError>            // 失败时回传数据库错误
#include <QVariant>             // 绑定查询参数与读取字段值

#include "core/DatabaseManager.h"   // 获取全局数据库连接

namespace {

/**
 * @brief 执行查询并统一回传错误信息
 * @return 执行是否成功
 */
bool execAndCheck(QSqlQuery *query, const QString &what, QString *error)
{
    if (query->exec())
        return true;
    if (error)
        *error = what + QStringLiteral("失败: ") + query->lastError().text();
    return false;
}

/// 用户名唯一索引冲突 → 翻译成友好提示
QString friendlyError(const QString &what, const QSqlError &err)
{
    if (err.text().contains(QLatin1String("Duplicate")))
        return QStringLiteral("该用户名已存在，请更换");
    return what + QStringLiteral("失败: ") + err.text();
}

/**
 * @brief 明文密码转 SHA256 十六进制 (与 MySQL SHA2(x,256) 结果一致)
 */
QString sha256(const QString &text)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256).toHex());
}

/**
 * @brief 从查询当前行读取用户实体
 *        列序: id/用户名/姓名/角色/refId/status/创建时间/关联对象文本
 */
SysUserRecord readRow(QSqlQuery &q)
{
    SysUserRecord u;
    u.id        = q.value(0).toInt();
    u.username  = q.value(1).toString();
    u.realName  = q.value(2).toString();
    u.role      = q.value(3).toString();
    u.refId     = q.value(4).toInt();
    u.active    = q.value(5).toInt() == 1;
    u.createdAt = q.value(6).toString();
    u.refText   = q.value(7).toString();
    return u;
}

}  // namespace

/**
 * @brief 分页条件查询用户列表 (关联对象文本由 CASE 子查询拼出)
 */
QList<SysUserRecord> UserManageService::query(const QString &keyword,
                                              const QString &role,
                                              int page, int pageSize,
                                              int *total, QString *error)
{
    QList<SysUserRecord> result;

    QStringList cond;
    QVariantList binds;
    if (!keyword.isEmpty()) {
        cond << QStringLiteral("(u.username LIKE ? OR u.real_name LIKE ?)");
        binds << ('%' + keyword + '%') << ('%' + keyword + '%');
    }
    if (!role.isEmpty()) {
        cond << QStringLiteral("u.role = ?");
        binds << role;
    }
    const QString whereSql = cond.isEmpty()
                                 ? QString()
                                 : QStringLiteral(" WHERE ") + cond.join(QStringLiteral(" AND "));

    const QString selectSql = QStringLiteral(
        "SELECT u.id, u.username, u.real_name, u.role, IFNULL(u.ref_id, 0), "
        "       u.status, DATE_FORMAT(u.created_at, '%Y-%m-%d %H:%i'), "
        "       COALESCE(CASE u.role "
        "           WHEN 'teacher' THEN (SELECT CONCAT(te.teacher_no, '-', te.name) "
        "                                FROM teacher te WHERE te.id = u.ref_id) "
        "           WHEN 'student' THEN (SELECT CONCAT(st.student_no, '-', st.name) "
        "                                FROM student st WHERE st.id = u.ref_id) "
        "           ELSE '' END, '') "
        "FROM sys_user u");

    QSqlDatabase db = DatabaseManager::instance().database();

    QSqlQuery countQuery(db);
    countQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM sys_user u") + whereSql);
    for (const QVariant &v : binds)
        countQuery.addBindValue(v);
    if (!execAndCheck(&countQuery, QStringLiteral("统计用户总数"), error))
        return result;
    if (total)
        *total = countQuery.next() ? countQuery.value(0).toInt() : 0;

    QSqlQuery dataQuery(db);
    dataQuery.prepare(selectSql + whereSql +
                      QStringLiteral(" ORDER BY u.role, u.username LIMIT ? OFFSET ?"));
    for (const QVariant &v : binds)
        dataQuery.addBindValue(v);
    dataQuery.addBindValue(pageSize);
    dataQuery.addBindValue((page - 1) * pageSize);
    if (!execAndCheck(&dataQuery, QStringLiteral("查询用户列表"), error))
        return result;

    while (dataQuery.next())
        result.append(readRow(dataQuery));
    return result;
}

/**
 * @brief 按角色列出可关联的人员选项 (teacher -> 教师表 / student -> 学生表)
 */
QList<QPair<int, QString>> UserManageService::personOptions(const QString &role,
                                                            QString *error)
{
    QList<QPair<int, QString>> options;
    QSqlQuery q(DatabaseManager::instance().database());
    if (role == QLatin1String("teacher")) {
        q.prepare(QStringLiteral(
            "SELECT id, CONCAT(teacher_no, '-', name) FROM teacher ORDER BY teacher_no"));
    } else if (role == QLatin1String("student")) {
        q.prepare(QStringLiteral(
            "SELECT id, CONCAT(student_no, '-', name) FROM student ORDER BY student_no"));
    } else {
        return options;   // admin 不需要关联人员
    }
    if (!execAndCheck(&q, QStringLiteral("查询关联人员"), error))
        return options;
    while (q.next())
        options.append(qMakePair(q.value(0).toInt(), q.value(1).toString()));
    return options;
}

/**
 * @brief 新增用户 (密码 SHA256 加密; admin 无需关联人员, ref_id 写 NULL)
 */
bool UserManageService::add(const QString &username, const QString &password,
                            const QString &realName, const QString &role,
                            int refId, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "INSERT INTO sys_user (username, password, real_name, role, ref_id, status) "
        "VALUES (?, ?, ?, ?, ?, 1)"));
    q.addBindValue(username);
    q.addBindValue(sha256(password));
    q.addBindValue(realName);
    q.addBindValue(role);
    q.addBindValue(role != QLatin1String("admin") && refId > 0
                       ? QVariant(refId) : QVariant());
    if (!execAndCheck(&q, QStringLiteral("新增用户"), error)) {
        if (error)
            *error = friendlyError(QStringLiteral("新增用户"), q.lastError());
        return false;
    }
    return true;
}

/**
 * @brief 编辑用户 (只改姓名/角色/关联人员, 用户名与密码不可改)
 */
bool UserManageService::update(int id, const QString &realName,
                               const QString &role, int refId, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "UPDATE sys_user SET real_name = ?, role = ?, ref_id = ? WHERE id = ?"));
    q.addBindValue(realName);
    q.addBindValue(role);
    q.addBindValue(role != QLatin1String("admin") && refId > 0
                       ? QVariant(refId) : QVariant());
    q.addBindValue(id);
    if (!execAndCheck(&q, QStringLiteral("更新用户"), error)) {
        if (error)
            *error = friendlyError(QStringLiteral("更新用户"), q.lastError());
        return false;
    }
    return true;
}

/**
 * @brief 重置密码 (新密码 SHA256 加密后写库)
 */
bool UserManageService::resetPassword(int id, const QString &newPassword, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("UPDATE sys_user SET password = ? WHERE id = ?"));
    q.addBindValue(sha256(newPassword));
    q.addBindValue(id);
    return execAndCheck(&q, QStringLiteral("重置密码"), error);
}

/**
 * @brief 启用/禁用账号 (status: 1=启用, 0=禁用; 登录时校验)
 */
bool UserManageService::setStatus(int id, bool active, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("UPDATE sys_user SET status = ? WHERE id = ?"));
    q.addBindValue(active ? 1 : 0);
    q.addBindValue(id);
    return execAndCheck(&q, QStringLiteral("修改账号状态"), error);
}

/**
 * @brief 删除用户 (界面层应禁止删除当前登录的 admin 自己)
 */
bool UserManageService::remove(int id, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("DELETE FROM sys_user WHERE id = ?"));
    q.addBindValue(id);
    return execAndCheck(&q, QStringLiteral("删除用户"), error);
}
