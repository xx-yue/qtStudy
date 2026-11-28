#include "StudentService.h"

#include <QSqlDatabase>   // 取连接对象传给 QSqlQuery
#include <QSqlQuery>      // 执行查询/增删改语句
#include <QSqlError>      // 失败时回传数据库错误
#include <QVariant>       // 绑定查询参数与读取字段值

#include "core/DatabaseManager.h"   // 获取全局数据库连接

namespace {

/** WHERE 条件拼装结果: 条件串 + 对应的绑定值序列 */
struct Where {
    QString sql;          ///< 不含 WHERE 关键字的条件串, 空串表示无条件
    QVariantList binds;   ///< 与 sql 中 ? 一一对应的绑定值
};

/**
 * @brief 按筛选条件拼装 WHERE 子句 (学号/姓名模糊 + 年级精确)
 * @return 条件串与绑定值 (可能为空 = 无条件)
 */
Where buildWhere(const QString &noKeyword, const QString &nameKeyword,
                 const QString &grade)
{
    Where w;
    if (!noKeyword.isEmpty()) {
        w.sql += (w.sql.isEmpty() ? QString() : QStringLiteral(" AND "))
                 + QStringLiteral("s.student_no LIKE ?");
        w.binds << ('%' + noKeyword + '%');
    }
    if (!nameKeyword.isEmpty()) {
        w.sql += (w.sql.isEmpty() ? QString() : QStringLiteral(" AND "))
                 + QStringLiteral("s.name LIKE ?");
        w.binds << ('%' + nameKeyword + '%');
    }
    if (!grade.isEmpty()) {
        w.sql += (w.sql.isEmpty() ? QString() : QStringLiteral(" AND "))
                 + QStringLiteral("LEFT(s.student_no, 4) = ?");
        w.binds << grade.left(4);
    }
    return w;
}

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

/// 学号唯一索引冲突 → 翻译成友好提示
QString friendlyError(const QString &what, const QSqlError &err)
{
    if (err.text().contains(QLatin1String("Duplicate")))
        return QStringLiteral("该学号已存在，请勿重复添加");
    return what + QStringLiteral("失败: ") + err.text();
}

}  // namespace

/**
 * @brief 分页条件查询学生列表 (总数 + 当前页数据两次查询)
 */
QList<Student> StudentService::query(const QString &noKeyword,
                                     const QString &nameKeyword,
                                     const QString &grade,
                                     int page, int pageSize,
                                     int *total, QString *error)
{
    QList<Student> result;
    const Where w = buildWhere(noKeyword, nameKeyword, grade);
    const QString whereSql = w.sql.isEmpty()
                                 ? QString()
                                 : QStringLiteral(" WHERE ") + w.sql;
    QSqlDatabase db = DatabaseManager::instance().database();

    // 1. 符合条件的总数
    QSqlQuery countQuery(db);
    countQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM student s") + whereSql);
    for (const QVariant &v : w.binds)
        countQuery.addBindValue(v);
    if (!execAndCheck(&countQuery, QStringLiteral("统计学生总数"), error))
        return result;
    if (total)
        *total = countQuery.next() ? countQuery.value(0).toInt() : 0;

    // 2. 当前页数据
    QSqlQuery dataQuery(db);
    dataQuery.prepare(QStringLiteral(
        "SELECT s.id, s.student_no, s.name, s.gender, "
        "       s.class_id, c.class_name, s.phone, s.enrollment_date "
        "FROM student s LEFT JOIN class c ON s.class_id = c.id") + whereSql +
        QStringLiteral(" ORDER BY s.student_no LIMIT ? OFFSET ?"));
    for (const QVariant &v : w.binds)
        dataQuery.addBindValue(v);
    dataQuery.addBindValue(pageSize);
    dataQuery.addBindValue((page - 1) * pageSize);
    if (!execAndCheck(&dataQuery, QStringLiteral("查询学生列表"), error))
        return result;

    while (dataQuery.next()) {
        Student s;
        s.id             = dataQuery.value(0).toInt();
        s.studentNo      = dataQuery.value(1).toString();
        s.name           = dataQuery.value(2).toString();
        s.gender         = dataQuery.value(3).toString();
        s.classId        = dataQuery.value(4).toInt();
        s.className      = dataQuery.value(5).toString();
        s.phone          = dataQuery.value(6).toString();
        s.enrollmentDate = dataQuery.value(7).toDate();
        result.append(s);
    }
    return result;
}

/**
 * @brief 年级下拉选项: 从学号前四位去重得到
 * @return ["2021级", "2022级", ...]
 */
QStringList StudentService::gradeOptions(QString *error)
{
    QStringList grades;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "SELECT DISTINCT LEFT(student_no, 4) FROM student ORDER BY 1"));
    if (!execAndCheck(&q, QStringLiteral("查询年级选项"), error))
        return grades;
    while (q.next())
        grades << q.value(0).toString() + QStringLiteral("级");
    return grades;
}

/**
 * @brief 班级下拉选项 (id, 班级名), 供新增/编辑学生对话框使用
 */
QList<QPair<int, QString>> StudentService::classOptions(QString *error)
{
    QList<QPair<int, QString>> options;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("SELECT id, class_name FROM class ORDER BY id"));
    if (!execAndCheck(&q, QStringLiteral("查询班级选项"), error))
        return options;
    while (q.next())
        options.append(qMakePair(q.value(0).toInt(), q.value(1).toString()));
    return options;
}

/**
 * @brief 新增学生 (INSERT, 学号重复时返回友好提示)
 */
bool StudentService::add(const Student &s, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "INSERT INTO student (student_no, name, gender, class_id, phone, enrollment_date) "
        "VALUES (?, ?, ?, ?, ?, ?)"));
    q.addBindValue(s.studentNo);
    q.addBindValue(s.name);
    q.addBindValue(s.gender);
    q.addBindValue(s.classId);
    q.addBindValue(s.phone);
    q.addBindValue(s.enrollmentDate);
    if (!execAndCheck(&q, QStringLiteral("新增学生"), error)) {
        if (error)
            *error = friendlyError(QStringLiteral("新增学生"), q.lastError());
        return false;
    }
    return true;
}

/**
 * @brief 按主键更新学生全部可编辑字段
 */
bool StudentService::update(const Student &s, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "UPDATE student SET student_no = ?, name = ?, gender = ?, "
        "class_id = ?, phone = ?, enrollment_date = ? WHERE id = ?"));
    q.addBindValue(s.studentNo);
    q.addBindValue(s.name);
    q.addBindValue(s.gender);
    q.addBindValue(s.classId);
    q.addBindValue(s.phone);
    q.addBindValue(s.enrollmentDate);
    q.addBindValue(s.id);
    if (!execAndCheck(&q, QStringLiteral("更新学生"), error)) {
        if (error)
            *error = friendlyError(QStringLiteral("更新学生"), q.lastError());
        return false;
    }
    return true;
}

/**
 * @brief 按主键删除学生 (选课/成绩记录由外键级联删除)
 */
bool StudentService::remove(int id, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("DELETE FROM student WHERE id = ?"));
    q.addBindValue(id);
    if (!execAndCheck(&q, QStringLiteral("删除学生"), error)) {
        if (error)
            *error = friendlyError(QStringLiteral("删除学生"), q.lastError());
        return false;
    }
    return true;
}
