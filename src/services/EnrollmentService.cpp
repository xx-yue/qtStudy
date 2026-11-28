#include "EnrollmentService.h"

#include <QSqlDatabase>   // 取连接对象 + 抢课事务管理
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

}  // namespace

/**
 * @brief 某课程的选课学生列表 (先总数后当前页, 按学号排序)
 */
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

/**
 * @brief 未选某课程的学生列表 (NOT IN 子查询排除, 可按学号/姓名/年级过滤)
 */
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

/**
 * @brief 选课 (管理端手动选课同样走事务抢课逻辑, 保证容量约束)
 */
bool EnrollmentService::enroll(int studentId, int courseId, QString *error)
{
    // 管理端手动选课同样走事务抢课逻辑, 保证容量约束
    return grabCourse(studentId, courseId, error);
}

/**
 * @brief 退课 (DELETE 选课记录; 触发器联动: 人数 -1, 删除成绩记录)
 */
bool EnrollmentService::withdraw(int scId, QString *error)
{
    QSqlQuery q(DatabaseManager::instance().database());
    q.prepare(QStringLiteral("DELETE FROM student_course WHERE id = ?"));
    q.addBindValue(scId);
    return execAndCheck(&q, QStringLiteral("退课"), error);
}

/**
 * @brief 选课中心: 全部课程列表, EXISTS 子查询标记当前学生是否已选修
 */
QList<GrabCourseRecord> EnrollmentService::availableCourses(int studentId,
                                                            int page, int pageSize,
                                                            int *total, QString *error)
{
    QList<GrabCourseRecord> result;
    QSqlDatabase db = DatabaseManager::instance().database();

    QSqlQuery countQuery(db);
    countQuery.prepare(QStringLiteral("SELECT COUNT(*) FROM course"));
    if (!execAndCheck(&countQuery, QStringLiteral("统计课程总数"), error))
        return result;
    if (total)
        *total = countQuery.next() ? countQuery.value(0).toInt() : 0;

    QSqlQuery dataQuery(db);
    dataQuery.prepare(QStringLiteral(
        "SELECT c.id, c.course_no, c.course_name, "
        "       IFNULL(t.name, '未分配'), c.credit, c.hours, "
        "       c.capacity, c.enrolled_count, "
        "       EXISTS(SELECT 1 FROM student_course sc "
        "              WHERE sc.student_id = ? AND sc.course_id = c.id) "
        "FROM course c LEFT JOIN teacher t ON t.id = c.teacher_id "
        "ORDER BY c.course_no LIMIT ? OFFSET ?"));
    dataQuery.addBindValue(studentId);
    dataQuery.addBindValue(pageSize);
    dataQuery.addBindValue((page - 1) * pageSize);
    if (!execAndCheck(&dataQuery, QStringLiteral("查询选课中心"), error))
        return result;

    while (dataQuery.next()) {
        GrabCourseRecord r;
        r.courseId      = dataQuery.value(0).toInt();
        r.courseNo      = dataQuery.value(1).toString();
        r.courseName    = dataQuery.value(2).toString();
        r.teacherName   = dataQuery.value(3).toString();
        r.credit        = dataQuery.value(4).toDouble();
        r.hours         = dataQuery.value(5).toInt();
        r.capacity      = dataQuery.value(6).toInt();
        r.enrolledCount = dataQuery.value(7).toInt();
        r.selected      = dataQuery.value(8).toInt() == 1;
        result.append(r);
    }
    return result;
}

/**
 * @brief 抢课核心: 事务 + FOR UPDATE 行锁防止并发超卖
 *
 * 流程: BEGIN -> 锁课程行(并发在此串行排队) -> 校验人数<容量
 *       -> INSERT 选课(触发器联动) -> COMMIT
 * 任何一步失败都 ROLLBACK, 保证人数与容量约束不被破坏
 */
bool EnrollmentService::grabCourse(int studentId, int courseId, QString *error)
{
    QSqlDatabase db = DatabaseManager::instance().database();
    if (!db.transaction()) {
        if (error)
            *error = QStringLiteral("无法开启数据库事务, 抢课失败");
        return false;
    }

    QSqlQuery q(db);

    // 1. 锁定课程行: 同一门课的并发抢课在此处串行排队
    q.prepare(QStringLiteral(
        "SELECT enrolled_count, capacity FROM course WHERE id = ? FOR UPDATE"));
    q.addBindValue(courseId);
    if (!execAndCheck(&q, QStringLiteral("锁定课程"), error) || !q.next()) {
        db.rollback();
        if (error && error->isEmpty())
            *error = QStringLiteral("课程不存在");
        return false;
    }
    const int count = q.value(0).toInt();
    const int capacity = q.value(1).toInt();
    if (count >= capacity) {
        db.rollback();
        if (error)
            *error = QStringLiteral("手慢了! 该课程人数已满 (%1/%2)")
                         .arg(count).arg(capacity);
        return false;
    }

    // 2. 插入选课记录 (事务内触发器联动: 人数 +1, 自动生成待录入成绩)
    q.prepare(QStringLiteral(
        "INSERT INTO student_course (student_id, course_id, select_date) "
        "VALUES (?, ?, CURDATE())"));
    q.addBindValue(studentId);
    q.addBindValue(courseId);
    if (!execAndCheck(&q, QStringLiteral("选课"), error)) {
        db.rollback();
        if (error && q.lastError().text().contains(QLatin1String("Duplicate")))
            *error = QStringLiteral("您已选修该课程, 请勿重复抢课");
        return false;
    }

    // 3. 提交事务, 释放行锁
    if (!db.commit()) {
        db.rollback();
        if (error)
            *error = QStringLiteral("事务提交失败, 抢课未生效");
        return false;
    }
    return true;
}

/**
 * @brief 学生端"我的选课": 选课课程列表 + 授课教师 + 期末成绩(标量子查询)
 */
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
