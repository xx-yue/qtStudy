#include "ScoreService.h"

#include <QSqlDatabase>   // 取连接对象传给 QSqlQuery
#include <QSqlQuery>      // 执行查询/更新语句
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

}  // namespace

/**
 * @brief 分页条件查询成绩 (先查总数再查当前页)
 *
 * 角色数据范围: teacher 仅本人课程, student 仅本人, admin 不限。
 * 别名约定: sc=score, s=student, c=course, cl=class
 */
QList<ScoreRecord> ScoreService::query(const User &user,
                                       const QString &noKeyword,
                                       const QString &nameKeyword,
                                       int courseId, const QString &grade,
                                       const QString &examType,
                                       RecordStatus status,
                                       int page, int pageSize,
                                       int *total, QString *error)
{
    QList<ScoreRecord> result;

    // ---- 条件拼装 ----
    QStringList cond;
    QVariantList binds;

    // 角色数据范围
    if (user.isTeacher()) {
        cond << QStringLiteral("c.teacher_id = ?");
        binds << user.refId;
    } else if (user.isStudent()) {
        cond << QStringLiteral("s.id = ?");
        binds << user.refId;
    }

    if (!noKeyword.isEmpty()) {
        cond << QStringLiteral("s.student_no LIKE ?");
        binds << ('%' + noKeyword + '%');
    }
    if (!nameKeyword.isEmpty()) {
        cond << QStringLiteral("s.name LIKE ?");
        binds << ('%' + nameKeyword + '%');
    }
    if (courseId > 0) {
        cond << QStringLiteral("c.id = ?");
        binds << courseId;
    }
    if (!grade.isEmpty()) {
        cond << QStringLiteral("LEFT(s.student_no, 4) = ?");
        binds << grade.left(4);
    }
    if (!examType.isEmpty()) {
        cond << QStringLiteral("sc.exam_type = ?");
        binds << examType;
    }
    if (status == Pending) {
        cond << QStringLiteral("sc.score_value IS NULL");
    } else if (status == Recorded) {
        cond << QStringLiteral("sc.score_value IS NOT NULL");
    }

    const QString whereSql = cond.isEmpty()
                                 ? QString()
                                 : QStringLiteral(" WHERE ") + cond.join(QStringLiteral(" AND "));

    QSqlDatabase db = DatabaseManager::instance().database();

    // ---- 总数 ----
    QSqlQuery countQuery(db);
    countQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM score sc "
        "JOIN student s ON s.id = sc.student_id "
        "JOIN course c ON c.id = sc.course_id") + whereSql);
    for (const QVariant &v : binds)
        countQuery.addBindValue(v);
    if (!execAndCheck(&countQuery, QStringLiteral("统计成绩总数"), error))
        return result;
    if (total)
        *total = countQuery.next() ? countQuery.value(0).toInt() : 0;

    // ---- 当前页 ----
    QSqlQuery dataQuery(db);
    dataQuery.prepare(QStringLiteral(
        "SELECT sc.id, sc.student_id, sc.course_id, "
        "       s.student_no, s.name, cl.class_name, "
        "       c.course_no, c.course_name, sc.exam_type, "
        "       sc.score_value, sc.exam_date "
        "FROM score sc "
        "JOIN student s ON s.id = sc.student_id "
        "JOIN course c ON c.id = sc.course_id "
        "LEFT JOIN class cl ON cl.id = s.class_id") + whereSql +
        QStringLiteral(" ORDER BY c.course_no, s.student_no, sc.exam_type LIMIT ? OFFSET ?"));
    for (const QVariant &v : binds)
        dataQuery.addBindValue(v);
    dataQuery.addBindValue(pageSize);
    dataQuery.addBindValue((page - 1) * pageSize);
    if (!execAndCheck(&dataQuery, QStringLiteral("查询成绩列表"), error))
        return result;

    while (dataQuery.next()) {
        ScoreRecord r;
        r.id          = dataQuery.value(0).toInt();
        r.studentId   = dataQuery.value(1).toInt();
        r.courseId    = dataQuery.value(2).toInt();
        r.studentNo   = dataQuery.value(3).toString();
        r.studentName = dataQuery.value(4).toString();
        r.className   = dataQuery.value(5).toString();
        r.courseNo    = dataQuery.value(6).toString();
        r.courseName  = dataQuery.value(7).toString();
        r.examType    = dataQuery.value(8).toString();
        if (!dataQuery.value(9).isNull()) {
            r.hasValue = true;
            r.value = dataQuery.value(9).toDouble();
        }
        r.examDate = dataQuery.value(10).toDate();
        result.append(r);
    }
    return result;
}

/**
 * @brief 课程下拉选项, 按角色过滤:
 *        admin 全部 / teacher 本人授课 / student 本人已选
 */
QList<QPair<int, QString>> ScoreService::courseOptions(const User &user, QString *error)
{
    QList<QPair<int, QString>> options;
    QSqlQuery q(DatabaseManager::instance().database());

    QString sql = QStringLiteral("SELECT id, CONCAT(course_no, '-', course_name) FROM course");
    if (user.isTeacher()) {
        sql += QStringLiteral(" WHERE teacher_id = ?");
        q.prepare(sql);
        q.addBindValue(user.refId);
    } else if (user.isStudent()) {
        // 学生只能看到自己选了的课程
        sql += QStringLiteral(" WHERE id IN (SELECT course_id FROM student_course WHERE student_id = ?)");
        q.prepare(sql);
        q.addBindValue(user.refId);
    } else {
        q.prepare(sql + QStringLiteral(" ORDER BY id"));
    }

    if (!execAndCheck(&q, QStringLiteral("查询课程选项"), error))
        return options;
    while (q.next())
        options.append(qMakePair(q.value(0).toInt(), q.value(1).toString()));
    return options;
}

/**
 * @brief 录入/修改成绩 (UPDATE); hasValue=false 时写 NULL 恢复"待录入"
 */
bool ScoreService::updateValue(int scoreId, bool hasValue, double value,
                               const QDate &examDate, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "UPDATE score SET score_value = ?, exam_date = ? WHERE id = ?"));
    q.addBindValue(hasValue ? QVariant(value) : QVariant());
    q.addBindValue(examDate.isValid() ? QVariant(examDate) : QVariant());
    q.addBindValue(scoreId);
    return execAndCheck(&q, QStringLiteral("保存成绩"), error);
}

/**
 * @brief 某课程的不及格名单 (<60 分, 含期中/期末/补考), 按分数升序
 */
QList<ScoreRecord> ScoreService::failList(int courseId, QString *error)
{
    QList<ScoreRecord> result;
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral(
        "SELECT sc.id, sc.student_id, sc.course_id, "
        "       s.student_no, s.name, cl.class_name, "
        "       c.course_no, c.course_name, sc.exam_type, "
        "       sc.score_value, sc.exam_date "
        "FROM score sc "
        "JOIN student s ON s.id = sc.student_id "
        "JOIN course c ON c.id = sc.course_id "
        "LEFT JOIN class cl ON cl.id = s.class_id "
        "WHERE sc.course_id = ? AND sc.score_value IS NOT NULL "
        "      AND sc.score_value < 60 "
        "ORDER BY sc.score_value"));
    q.addBindValue(courseId);
    if (!execAndCheck(&q, QStringLiteral("查询不及格名单"), error))
        return result;

    while (q.next()) {
        ScoreRecord r;
        r.id          = q.value(0).toInt();
        r.studentId   = q.value(1).toInt();
        r.courseId    = q.value(2).toInt();
        r.studentNo   = q.value(3).toString();
        r.studentName = q.value(4).toString();
        r.className   = q.value(5).toString();
        r.courseNo    = q.value(6).toString();
        r.courseName  = q.value(7).toString();
        r.examType    = q.value(8).toString();
        r.hasValue    = true;
        r.value       = q.value(9).toDouble();
        r.examDate    = q.value(10).toDate();
        result.append(r);
    }
    return result;
}
