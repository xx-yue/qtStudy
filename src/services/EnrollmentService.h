#pragma once

#include <QDate>
#include <QList>
#include <QString>

#include "models/Student.h"

/**
 * @brief 选课业务服务（业务逻辑层）
 *
 * 选课/退课由数据库触发器联动:
 *   选课 -> course.enrolled_count +1 并自动生成"期末/NULL"成绩记录
 *   退课 -> course.enrolled_count -1 并级联删除成绩记录
 */
struct EnrollmentRecord
{
    int id = 0;             ///< student_course.id
    QString studentNo;
    QString studentName;
    QString className;
    QDate selectDate;
};

class EnrollmentService
{
public:
    /// 某课程的选课学生列表
    static QList<EnrollmentRecord> enrolledList(int courseId,
                                                int page, int pageSize,
                                                int *total, QString *error);

    /// 未选某课程的学生列表 (可按学号/姓名/年级过滤), 供添加选课对话框使用
    static QList<Student> notEnrolledList(int courseId,
                                          const QString &noKeyword,
                                          const QString &nameKeyword,
                                          const QString &grade,
                                          int page, int pageSize,
                                          int *total, QString *error);

    /// 选课; 同一学生重复选同一课程会被唯一索引拦截
    static bool enroll(int studentId, int courseId, QString *error);

    /// 退课 (scId = student_course.id)
    static bool withdraw(int scId, QString *error);
};
