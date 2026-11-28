#pragma once

#include <QString>   // 工号/姓名/职称/电话等文本字段类型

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
