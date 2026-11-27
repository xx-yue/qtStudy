#pragma once

#include <QList>
#include <QString>

#include "models/Course.h"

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

    static bool add(const Course &c, QString *error);
    static bool update(const Course &c, QString *error);
    static bool remove(int id, QString *error);
};
