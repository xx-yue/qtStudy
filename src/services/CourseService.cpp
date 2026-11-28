#include "CourseService.h"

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

/// 课程编号唯一索引冲突 → 翻译成友好提示
QString friendlyError(const QString &what, const QSqlError &err)
{
    if (err.text().contains(QLatin1String("Duplicate")))
        return QStringLiteral("该课程编号已存在，请勿重复添加");
    return what + QStringLiteral("失败: ") + err.text();
}

/**
 * @brief 从查询当前行读取课程实体
 *        列序: id/编号/名称/学分/学时/教师id/教师名/学期/已选人数/容量
 */
Course readRow(QSqlQuery &q)
{
    Course c;
    c.id            = q.value(0).toInt();
    c.courseNo      = q.value(1).toString();
    c.courseName    = q.value(2).toString();
    c.credit        = q.value(3).toDouble();
    c.hours         = q.value(4).toInt();
    c.teacherId     = q.value(5).toInt();
    c.teacherName   = q.value(6).toString();
    c.semester      = q.value(7).toString();
    c.enrolledCount = q.value(8).toInt();
    c.capacity      = q.value(9).toInt();
    return c;
}

}  // namespace

/**
 * @brief 分页查询课程列表, keyword 同时匹配编号与名称 (先总数后当前页)
 */
QList<Course> CourseService::query(const QString &keyword,
                                   int page, int pageSize,
                                   int *total, QString *error)
{
    QList<Course> result;
    QString whereSql;
    QVariantList binds;
    if (!keyword.isEmpty()) {
        whereSql = QStringLiteral(" WHERE c.course_no LIKE ? OR c.course_name LIKE ?");
        binds << ('%' + keyword + '%') << ('%' + keyword + '%');
    }

    QSqlDatabase db = DatabaseManager::instance().database();

    QSqlQuery countQuery(db);
    countQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM course c") + whereSql);
    for (const QVariant &v : binds)
        countQuery.addBindValue(v);
    if (!execAndCheck(&countQuery, QStringLiteral("统计课程总数"), error))
        return result;
    if (total)
        *total = countQuery.next() ? countQuery.value(0).toInt() : 0;

    QSqlQuery dataQuery(db);
    dataQuery.prepare(QStringLiteral(
        "SELECT c.id, c.course_no, c.course_name, c.credit, c.hours, "
        "       IFNULL(c.teacher_id, 0), IFNULL(t.name, '未分配'), "
        "       c.semester, c.enrolled_count, c.capacity "
        "FROM course c LEFT JOIN teacher t ON t.id = c.teacher_id") + whereSql +
        QStringLiteral(" ORDER BY c.course_no LIMIT ? OFFSET ?"));
    for (const QVariant &v : binds)
        dataQuery.addBindValue(v);
    dataQuery.addBindValue(pageSize);
    dataQuery.addBindValue((page - 1) * pageSize);
    if (!execAndCheck(&dataQuery, QStringLiteral("查询课程列表"), error))
        return result;

    while (dataQuery.next())
        result.append(readRow(dataQuery));
    return result;
}

/**
 * @brief 查询某教师授课的课程 (基础版, 不含成绩统计)
 */
QList<Course> CourseService::queryByTeacher(int teacherId,
                                            int page, int pageSize,
                                            int *total, QString *error)
{
    QList<Course> result;
    QSqlDatabase db = DatabaseManager::instance().database();

    QSqlQuery countQuery(db);
    countQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM course WHERE teacher_id = ?"));
    countQuery.addBindValue(teacherId);
    if (!execAndCheck(&countQuery, QStringLiteral("统计我的课程总数"), error))
        return result;
    if (total)
        *total = countQuery.next() ? countQuery.value(0).toInt() : 0;

    QSqlQuery dataQuery(db);
    dataQuery.prepare(QStringLiteral(
        "SELECT c.id, c.course_no, c.course_name, c.credit, c.hours, "
        "       IFNULL(c.teacher_id, 0), IFNULL(t.name, '未分配'), "
        "       c.semester, c.enrolled_count, c.capacity "
        "FROM course c LEFT JOIN teacher t ON t.id = c.teacher_id "
        "WHERE c.teacher_id = ? ORDER BY c.course_no LIMIT ? OFFSET ?"));
    dataQuery.addBindValue(teacherId);
    dataQuery.addBindValue(pageSize);
    dataQuery.addBindValue((page - 1) * pageSize);
    if (!execAndCheck(&dataQuery, QStringLiteral("查询我的课程"), error))
        return result;

    while (dataQuery.next())
        result.append(readRow(dataQuery));
    return result;
}

/**
 * @brief 查询某教师授课的课程 + 每门课的平均分/不及格人数
 *        (两个标量子查询: AVG(score_value) 与 COUNT(score_value<60))
 */
QList<CourseStat> CourseService::queryByTeacherWithStats(int teacherId,
                                                         int page, int pageSize,
                                                         int *total, QString *error)
{
    QList<CourseStat> result;
    QSqlDatabase db = DatabaseManager::instance().database();

    QSqlQuery countQuery(db);
    countQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM course WHERE teacher_id = ?"));
    countQuery.addBindValue(teacherId);
    if (!execAndCheck(&countQuery, QStringLiteral("统计我的课程总数"), error))
        return result;
    if (total)
        *total = countQuery.next() ? countQuery.value(0).toInt() : 0;

    QSqlQuery dataQuery(db);
    dataQuery.prepare(QStringLiteral(
        "SELECT c.id, c.course_no, c.course_name, c.credit, c.hours, "
        "       IFNULL(c.teacher_id, 0), IFNULL(t.name, '未分配'), "
        "       c.semester, c.enrolled_count, c.capacity, "
        "       (SELECT ROUND(AVG(sc.score_value), 1) FROM score sc "
        "        WHERE sc.course_id = c.id AND sc.score_value IS NOT NULL), "
        "       (SELECT COUNT(*) FROM score sc WHERE sc.course_id = c.id "
        "        AND sc.score_value IS NOT NULL AND sc.score_value < 60) "
        "FROM course c LEFT JOIN teacher t ON t.id = c.teacher_id "
        "WHERE c.teacher_id = ? ORDER BY c.course_no LIMIT ? OFFSET ?"));
    dataQuery.addBindValue(teacherId);
    dataQuery.addBindValue(pageSize);
    dataQuery.addBindValue((page - 1) * pageSize);
    if (!execAndCheck(&dataQuery, QStringLiteral("查询我的课程"), error))
        return result;

    while (dataQuery.next()) {
        CourseStat stat;
        stat.course.id            = dataQuery.value(0).toInt();
        stat.course.courseNo      = dataQuery.value(1).toString();
        stat.course.courseName    = dataQuery.value(2).toString();
        stat.course.credit        = dataQuery.value(3).toDouble();
        stat.course.hours         = dataQuery.value(4).toInt();
        stat.course.teacherId     = dataQuery.value(5).toInt();
        stat.course.teacherName   = dataQuery.value(6).toString();
        stat.course.semester      = dataQuery.value(7).toString();
        stat.course.enrolledCount = dataQuery.value(8).toInt();
        stat.course.capacity      = dataQuery.value(9).toInt();
        if (!dataQuery.value(10).isNull()) {
            stat.avgScore = dataQuery.value(10).toDouble();
        }
        stat.failCount = dataQuery.value(11).toInt();
        result.append(stat);
    }
    return result;
}

/**
 * @brief 新增课程 (INSERT, teacher_id 为 0 时写 NULL 表示未分配)
 */
bool CourseService::add(const Course &c, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "INSERT INTO course (course_no, course_name, credit, hours, teacher_id, semester, capacity) "
        "VALUES (?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(c.courseNo);
    q.addBindValue(c.courseName);
    q.addBindValue(c.credit);
    q.addBindValue(c.hours);
    q.addBindValue(c.teacherId > 0 ? QVariant(c.teacherId) : QVariant());
    q.addBindValue(c.semester);
    q.addBindValue(c.capacity);
    if (!execAndCheck(&q, QStringLiteral("新增课程"), error)) {
        if (error)
            *error = friendlyError(QStringLiteral("新增课程"), q.lastError());
        return false;
    }
    return true;
}

/**
 * @brief 按主键更新课程全部可编辑字段 (含容量)
 */
bool CourseService::update(const Course &c, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "UPDATE course SET course_no = ?, course_name = ?, credit = ?, hours = ?, "
        "teacher_id = ?, semester = ?, capacity = ? WHERE id = ?"));
    q.addBindValue(c.courseNo);
    q.addBindValue(c.courseName);
    q.addBindValue(c.credit);
    q.addBindValue(c.hours);
    q.addBindValue(c.teacherId > 0 ? QVariant(c.teacherId) : QVariant());
    q.addBindValue(c.semester);
    q.addBindValue(c.capacity);
    q.addBindValue(c.id);
    if (!execAndCheck(&q, QStringLiteral("更新课程"), error)) {
        if (error)
            *error = friendlyError(QStringLiteral("更新课程"), q.lastError());
        return false;
    }
    return true;
}

/**
 * @brief 按主键删除课程 (选课/成绩记录由外键级联删除)
 */
bool CourseService::remove(int id, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("DELETE FROM course WHERE id = ?"));
    q.addBindValue(id);
    if (!execAndCheck(&q, QStringLiteral("删除课程"), error)) {
        if (error)
            *error = friendlyError(QStringLiteral("删除课程"), q.lastError());
        return false;
    }
    return true;
}
