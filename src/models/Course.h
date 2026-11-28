#pragma once

#include <QString>   // 课程编号/名称/学期等文本字段类型

/**
 * @brief 课程实体（course 表, 含授课教师名冗余展示）
 */
struct Course
{
    int id = 0;
    QString courseNo;       ///< 课程编号
    QString courseName;
    double credit = 2.0;    ///< 学分
    int hours = 32;         ///< 学时
    int teacherId = 0;      ///< 授课教师, 0 = 未分配
    QString teacherName;    ///< 仅展示
    QString semester;       ///< 开课学期
    int enrolledCount = 0;  ///< 选课人数（触发器维护）
    int capacity = 30;      ///< 课程容量(最大选课人数)
};
