#pragma once

#include <QString>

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

    bool isAdmin() const   { return role == QLatin1String("admin"); }
    bool isTeacher() const { return role == QLatin1String("teacher"); }
    bool isStudent() const { return role == QLatin1String("student"); }

    /// 角色的中文显示名
    QString roleText() const
    {
        if (isAdmin())   return QStringLiteral("管理员");
        if (isTeacher()) return QStringLiteral("教师");
        return QStringLiteral("学生");
    }
};
