#pragma once

#include <QString>

/**
 * @brief 教师实体（对应 teacher 表）
 */
struct Teacher
{
    int id = 0;
    QString teacherNo;      ///< 工号
    QString name;
    QString gender;
    QString title;          ///< 职称
    QString phone;
};
