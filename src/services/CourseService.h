#pragma once

#include <QList>   // 返回的课程列表容器
#include <QString> // 查询关键字/错误信息等文本类型

#include "models/Course.h"  // 本服务操作的课程实体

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
    /// 分页查询, keyword 同时模糊匹配课程编号与课程名称
    static QList<Course> query(const QString &keyword,
                               int page, int pageSize,
                               int *total, QString *error);

    /// 查询某教师授课的课程 (基础版, 不含成绩统计)
    static QList<Course> queryByTeacher(int teacherId,
                                        int page, int pageSize,
                                        int *total, QString *error);

    /// 查询某教师授课的课程 + 每门课的平均分/不及格人数 (子查询统计)
    static QList<CourseStat> queryByTeacherWithStats(int teacherId,
                                                     int page, int pageSize,
                                                     int *total, QString *error);

    /// 新增课程 (编号唯一索引冲突时返回友好提示)
    static bool add(const Course &c, QString *error);

    /// 按主键更新课程信息 (含容量)
    static bool update(const Course &c, QString *error);

    /// 按主键删除课程 (选课/成绩记录由外键级联删除)
    static bool remove(int id, QString *error);
};
