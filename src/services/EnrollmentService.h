#pragma once

#include <QDate>    // 选课日期字段类型
#include <QList>    // 返回的记录列表容器
#include <QString>  // 学号/姓名/课程名等文本类型

#include "models/Student.h"  // notEnrolledList 返回的学生实体

/**
 * @brief 选课业务服务（业务逻辑层）
 *
 * 选课/退课由数据库触发器联动:
 *   选课 -> course.enrolled_count +1 并自动生成"期末/NULL"成绩记录
 *   退课 -> course.enrolled_count -1 并删除该生该课程的成绩记录
 */

/** 选课管理列表行: 某课程的选课学生 */
struct EnrollmentRecord
{
    int id = 0;             ///< student_course.id
    QString studentNo;
    QString studentName;
    QString className;
    QDate selectDate;
};

/// 学生端"我的选课"记录 (课程信息 + 期末成绩)
struct MyCourseRecord
{
    int scId = 0;           ///< student_course.id
    QString courseNo;
    QString courseName;
    QString teacherName;    ///< 授课教师
    QString semester;
    double credit = 0;
    int hours = 0;
    QDate selectDate;
    bool hasScore = false;  ///< 期末成绩是否已录入
    double score = 0;
};

/// 学生端"选课中心"记录
struct GrabCourseRecord
{
    int courseId = 0;
    QString courseNo;
    QString courseName;
    QString teacherName;
    double credit = 0;
    int hours = 0;
    int capacity = 0;       ///< 课程容量
    int enrolledCount = 0;  ///< 已选人数
    bool selected = false;  ///< 当前学生是否已选修

    /// 课程是否已满员
    bool full() const { return enrolledCount >= capacity; }

    /// 状态文案: 已选修 / 已满 / 可抢
    QString stateText() const
    {
        if (selected) return QStringLiteral("已选修");
        if (full())   return QStringLiteral("已满");
        return QStringLiteral("可抢");
    }
};

/**
 * @brief 选课/抢课业务服务
 */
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

    /// 选课 (内部走 grabCourse 事务逻辑, 保证容量约束)
    static bool enroll(int studentId, int courseId, QString *error);

    /// 退课 (scId = student_course.id; 触发器联动删成绩并减人数)
    static bool withdraw(int scId, QString *error);

    /// 学生端: 查询某学生的选课课程列表 (含授课教师与期末成绩)
    static QList<MyCourseRecord> myCourses(int studentId,
                                           int page, int pageSize,
                                           int *total, QString *error);

    /// 学生端"选课中心": 全部课程 + 容量/已选人数 + 当前学生是否已选
    static QList<GrabCourseRecord> availableCourses(int studentId,
                                                    int page, int pageSize,
                                                    int *total, QString *error);

    /**
     * @brief 抢课 (事务 + 行锁, 防止并发抢课超过课程容量)
     *
     * 流程: BEGIN -> SELECT ... FOR UPDATE 锁定课程行 (同一课程的并发抢课在此排队)
     *       -> 校验 enrolled_count < capacity -> INSERT -> COMMIT
     * 成功后触发器联动: 选课人数 +1, 自动生成"期末/待录入"成绩记录
     */
    static bool grabCourse(int studentId, int courseId, QString *error);
};
