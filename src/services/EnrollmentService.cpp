#include "EnrollmentService.h"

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

}  // namespace

QList<EnrollmentRecord> EnrollmentService::enrolledList(int courseId,
                                                        int page, int pageSize,
                                                        int *total, QString *error)
{
    QList<EnrollmentRecord> result;
    QSqlDatabase db = DatabaseManager::instance().database();

    QSqlQuery countQuery(db);
    countQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM student_course sc WHERE sc.course_id = ?"));
    countQuery.addBindValue(courseId);
    if (!execAndCheck(&countQuery, QStringLiteral("统计选课人数"), error))
        return result;
    if (total)
        *total = countQuery.next() ? countQuery.value(0).toInt() : 0;

    QSqlQuery dataQuery(db);
    dataQuery.prepare(QStringLiteral(
        "SELECT sc.id, s.student_no, s.name, c.class_name, sc.select_date "
        "FROM student_course sc "
        "JOIN student s ON s.id = sc.student_id "
        "LEFT JOIN class c ON c.id = s.class_id "
        "WHERE sc.course_id = ? ORDER BY s.student_no LIMIT ? OFFSET ?"));
    dataQuery.addBindValue(courseId);
    dataQuery.addBindValue(pageSize);
    dataQuery.addBindValue((page - 1) * pageSize);
    if (!execAndCheck(&dataQuery, QStringLiteral("查询选课列表"), error))
        return result;

    while (dataQuery.next()) {
        EnrollmentRecord r;
        r.id         = dataQuery.value(0).toInt();
        r.studentNo  = dataQuery.value(1).toString();
        r.studentName = dataQuery.value(2).toString();
        r.className  = dataQuery.value(3).toString();
        r.selectDate = dataQuery.value(4).toDate();
        result.append(r);
    }
    return result;
}

QList<Student> EnrollmentService::notEnrolledList(int courseId,
                                                  const QString &noKeyword,
                                                  const QString &nameKeyword,
                                                  const QString &grade,
                                                  int page, int pageSize,
                                                  int *total, QString *error)
{
    QList<Student> result;

    QStringList cond;
    QVariantList binds;
    if (!noKeyword.isEmpty()) {
        cond << QStringLiteral("s.student_no LIKE ?");
        binds << ('%' + noKeyword + '%');
    }
    if (!nameKeyword.isEmpty()) {
        cond << QStringLiteral("s.name LIKE ?");
        binds << ('%' + nameKeyword + '%');
    }
    if (!grade.isEmpty()) {
        cond << QStringLiteral("LEFT(s.student_no, 4) = ?");
        binds << grade.left(4);
    }
    const QString condSql = cond.isEmpty()
                                ? QString()
                                : QStringLiteral(" AND ") + cond.join(QStringLiteral(" AND "));
    const QString notEnrolledSql = QStringLiteral(
        "s.id NOT IN (SELECT student_id FROM student_course WHERE course_id = ?)");

    QSqlDatabase db = DatabaseManager::instance().database();

    QSqlQuery countQuery(db);
    countQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM student s WHERE ") + notEnrolledSql + condSql);
    countQuery.addBindValue(courseId);
    for (const QVariant &v : binds)
        countQuery.addBindValue(v);
    if (!execAndCheck(&countQuery, QStringLiteral("统计未选课学生数"), error))
        return result;
    if (total)
        *total = countQuery.next() ? countQuery.value(0).toInt() : 0;

    QSqlQuery dataQuery(db);
    dataQuery.prepare(QStringLiteral(
        "SELECT s.id, s.student_no, s.name, s.gender, s.class_id, c.class_name, "
        "       s.phone, s.enrollment_date "
        "FROM student s LEFT JOIN class c ON c.id = s.class_id "
        "WHERE ") + notEnrolledSql + condSql +
        QStringLiteral(" ORDER BY s.student_no LIMIT ? OFFSET ?"));
    dataQuery.addBindValue(courseId);
    for (const QVariant &v : binds)
        dataQuery.addBindValue(v);
    dataQuery.addBindValue(pageSize);
    dataQuery.addBindValue((page - 1) * pageSize);
    if (!execAndCheck(&dataQuery, QStringLiteral("查询未选课学生"), error))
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

bool EnrollmentService::enroll(int studentId, int courseId, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "INSERT INTO student_course (student_id, course_id, select_date) "
        "VALUES (?, ?, CURDATE())"));
    q.addBindValue(studentId);
    q.addBindValue(courseId);
    if (!execAndCheck(&q, QStringLiteral("选课"), error)) {
        if (error && q.lastError().text().contains(QLatin1String("Duplicate")))
            *error = QStringLiteral("该学生已选修此课程，请勿重复选课");
        return false;
    }
    // 触发器已联动: enrolled_count +1, 自动生成"期末/NULL"成绩记录
    return true;
}

bool EnrollmentService::withdraw(int scId, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("DELETE FROM student_course WHERE id = ?"));
    q.addBindValue(scId);
    return execAndCheck(&q, QStringLiteral("退课"), error);
}

QList<MyCourseRecord> EnrollmentService::myCourses(int studentId,
                                                   int page, int pageSize,
                                                   int *total, QString *error)
{
    QList<MyCourseRecord> result;
    QSqlDatabase db = DatabaseManager::instance().database();

    QSqlQuery countQuery(db);
    countQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM student_course WHERE student_id = ?"));
    countQuery.addBindValue(studentId);
    if (!execAndCheck(&countQuery, QStringLiteral("统计我的选课总数"), error))
        return result;
    if (total)
        *total = countQuery.next() ? countQuery.value(0).toInt() : 0;

    QSqlQuery dataQuery(db);
    dataQuery.prepare(QStringLiteral(
        "SELECT sc.id, c.course_no, c.course_name, "
        "       IFNULL(t.name, '未分配'), c.semester, c.credit, c.hours, "
        "       sc.select_date, "
        "       (SELECT score_value FROM score s WHERE s.student_id = sc.student_id "
        "        AND s.course_id = sc.course_id AND s.exam_type = '期末') "
        "FROM student_course sc "
        "JOIN course c ON c.id = sc.course_id "
        "LEFT JOIN teacher t ON t.id = c.teacher_id "
        "WHERE sc.student_id = ? ORDER BY c.course_no LIMIT ? OFFSET ?"));
    dataQuery.addBindValue(studentId);
    dataQuery.addBindValue(pageSize);
    dataQuery.addBindValue((page - 1) * pageSize);
    if (!execAndCheck(&dataQuery, QStringLiteral("查询我的选课"), error))
        return result;

    while (dataQuery.next()) {
        MyCourseRecord r;
        r.scId        = dataQuery.value(0).toInt();
        r.courseNo    = dataQuery.value(1).toString();
        r.courseName  = dataQuery.value(2).toString();
        r.teacherName = dataQuery.value(3).toString();
        r.semester    = dataQuery.value(4).toString();
        r.credit      = dataQuery.value(5).toDouble();
        r.hours       = dataQuery.value(6).toInt();
        r.selectDate  = dataQuery.value(7).toDate();
        if (!dataQuery.value(8).isNull()) {
            r.hasScore = true;
            r.score = dataQuery.value(8).toDouble();
        }
        result.append(r);
    }
    return result;
}
