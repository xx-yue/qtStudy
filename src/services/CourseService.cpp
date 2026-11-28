#include "CourseService.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

#include "core/DatabaseManager.h"

namespace {

bool execAndCheck(QSqlQuery *query, const QString &what, QString *error)
{
    if (query->exec())
        return true;
    if (error)
        *error = what + QStringLiteral("失败: ") + query->lastError().text();
    return false;
}

QString friendlyError(const QString &what, const QSqlError &err)
{
    if (err.text().contains(QLatin1String("Duplicate")))
        return QStringLiteral("该课程编号已存在，请勿重复添加");
    return what + QStringLiteral("失败: ") + err.text();
}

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
