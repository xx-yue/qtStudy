#pragma once

#include <QString>   // 登录名/姓名/角色等文本字段类型

/**
 * @brief 登录用户实体（对应 sys_user 表）
 */
struct User
{
    int id = 0;
    QString username;   ///< 登录名
    QString realName;   ///< 真实姓名
    QString role;       ///< admin / teacher / student
    int refId = 0;      ///< 关联的 student.id 或 teacher.id，admin 为 0

    /// 是否管理员
    bool isAdmin() const   { return role == QLatin1String("admin"); }
    /// 是否教师
    bool isTeacher() const { return role == QLatin1String("teacher"); }
    /// 是否学生
    bool isStudent() const { return role == QLatin1String("student"); }

    /// 角色的中文显示名
    QString roleText() const
    {
        if (isAdmin())   return QStringLiteral("管理员");
        if (isTeacher()) return QStringLiteral("教师");
        return QStringLiteral("学生");
    }
};
