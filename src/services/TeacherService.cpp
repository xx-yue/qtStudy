#include "TeacherService.h"

#include <QSqlDatabase>   // 取连接对象传给 QSqlQuery
#include <QSqlQuery>      // 执行查询/增删改语句
#include <QSqlError>      // 失败时回传数据库错误
#include <QVariant>       // 绑定查询参数与读取字段值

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

/// 工号唯一索引冲突 → 翻译成友好提示
QString friendlyError(const QString &what, const QSqlError &err)
{
    if (err.text().contains(QLatin1String("Duplicate")))
        return QStringLiteral("该工号已存在，请勿重复添加");
    return what + QStringLiteral("失败: ") + err.text();
}

/**
 * @brief 从查询当前行读取教师实体 (列序: id/工号/姓名/性别/职称/电话)
 */
Teacher readRow(QSqlQuery &q)
{
    Teacher t;
    t.id        = q.value(0).toInt();
    t.teacherNo = q.value(1).toString();
    t.name      = q.value(2).toString();
    t.gender    = q.value(3).toString();
    t.title     = q.value(4).toString();
    t.phone     = q.value(5).toString();
    return t;
}

}  // namespace

/**
 * @brief 分页条件查询教师列表 (先查总数再查当前页)
 */
QList<Teacher> TeacherService::query(const QString &noKeyword,
                                     const QString &nameKeyword,
                                     int page, int pageSize,
                                     int *total, QString *error)
{
    QList<Teacher> result;
    QStringList cond;
    QVariantList binds;
    if (!noKeyword.isEmpty()) {
        cond << QStringLiteral("teacher_no LIKE ?");
        binds << ('%' + noKeyword + '%');
    }
    if (!nameKeyword.isEmpty()) {
        cond << QStringLiteral("name LIKE ?");
        binds << ('%' + nameKeyword + '%');
    }
    const QString whereSql = cond.isEmpty()
                                 ? QString()
                                 : QStringLiteral(" WHERE ") + cond.join(QStringLiteral(" AND "));

    QSqlDatabase db = DatabaseManager::instance().database();

    QSqlQuery countQuery(db);
    countQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM teacher") + whereSql);
    for (const QVariant &v : binds)
        countQuery.addBindValue(v);
    if (!execAndCheck(&countQuery, QStringLiteral("统计教师总数"), error))
        return result;
    if (total)
        *total = countQuery.next() ? countQuery.value(0).toInt() : 0;

    QSqlQuery dataQuery(db);
    dataQuery.prepare(QStringLiteral(
        "SELECT id, teacher_no, name, gender, title, phone FROM teacher") + whereSql +
        QStringLiteral(" ORDER BY teacher_no LIMIT ? OFFSET ?"));
    for (const QVariant &v : binds)
        dataQuery.addBindValue(v);
    dataQuery.addBindValue(pageSize);
    dataQuery.addBindValue((page - 1) * pageSize);
    if (!execAndCheck(&dataQuery, QStringLiteral("查询教师列表"), error))
        return result;

    while (dataQuery.next())
        result.append(readRow(dataQuery));
    return result;
}

/**
 * @brief 教师下拉选项 "工号-姓名", 供课程/用户对话框关联教师使用
 */
QList<QPair<int, QString>> TeacherService::options(QString *error)
{
    QList<QPair<int, QString>> options;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "SELECT id, CONCAT(teacher_no, '-', name) FROM teacher ORDER BY teacher_no"));
    if (!execAndCheck(&q, QStringLiteral("查询教师选项"), error))
        return options;
    while (q.next())
        options.append(qMakePair(q.value(0).toInt(), q.value(1).toString()));
    return options;
}

/**
 * @brief 新增教师 (INSERT, 工号重复时返回友好提示)
 */
bool TeacherService::add(const Teacher &t, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "INSERT INTO teacher (teacher_no, name, gender, title, phone) "
        "VALUES (?, ?, ?, ?, ?)"));
    q.addBindValue(t.teacherNo);
    q.addBindValue(t.name);
    q.addBindValue(t.gender);
    q.addBindValue(t.title);
    q.addBindValue(t.phone);
    if (!execAndCheck(&q, QStringLiteral("新增教师"), error)) {
        if (error)
            *error = friendlyError(QStringLiteral("新增教师"), q.lastError());
        return false;
    }
    return true;
}

/**
 * @brief 按主键更新教师全部可编辑字段
 */
bool TeacherService::update(const Teacher &t, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "UPDATE teacher SET teacher_no = ?, name = ?, gender = ?, title = ?, phone = ? "
        "WHERE id = ?"));
    q.addBindValue(t.teacherNo);
    q.addBindValue(t.name);
    q.addBindValue(t.gender);
    q.addBindValue(t.title);
    q.addBindValue(t.phone);
    q.addBindValue(t.id);
    if (!execAndCheck(&q, QStringLiteral("更新教师"), error)) {
        if (error)
            *error = friendlyError(QStringLiteral("更新教师"), q.lastError());
        return false;
    }
    return true;
}

/**
 * @brief 按主键删除教师 (外键 SET NULL: 其课程授课教师变"未分配")
 */
bool TeacherService::remove(int id, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("DELETE FROM teacher WHERE id = ?"));
    q.addBindValue(id);
    if (!execAndCheck(&q, QStringLiteral("删除教师"), error)) {
        if (error)
            *error = friendlyError(QStringLiteral("删除教师"), q.lastError());
        return false;
    }
    return true;
}
