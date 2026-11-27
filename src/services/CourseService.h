#pragma once

#include <QList>
#include <QString>

#include "models/Course.h"

/**
 * @brief 带成绩统计的课程 (教师端"我的课程"页面)
 */
struct CourseStat
{
    Course course;
    double avgScore = -1.0;   ///< 平均分, -1 = 该课程尚无已录入成绩
    int failCount = 0;        ///< 不及格(<60)人数
};

/**
 * @brief 课程业务服务（业务逻辑层, 不含 UI）
 */
class CourseService
{
public:
    /// keyword 同时模糊匹配课程编号与课程名称
    static QList<Course> query(const QString &keyword,
                               int page, int pageSize,
                               int *total, QString *error);

    /// 查询某教师授课的课程 (教师端"我的课程"页面)
    static QList<Course> queryByTeacher(int teacherId,
                                        int page, int pageSize,
                                        int *total, QString *error);

    /// 查询某教师授课的课程 + 每门课的平均分/不及格人数
    static QList<CourseStat> queryByTeacherWithStats(int teacherId,
                                                     int page, int pageSize,
                                                     int *total, QString *error);

    static bool add(const Course &c, QString *error);
    static bool update(const Course &c, QString *error);
    static bool remove(int id, QString *error);
};
