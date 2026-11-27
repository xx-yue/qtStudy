#pragma once

#include <QString>

/**
 * @brief 系统用户实体（sys_user 表）
 */
struct SysUserRecord
{
    int id = 0;
    QString username;
    QString realName;
    QString role;           ///< admin / teacher / student
    int refId = 0;          ///< 关联 student/teacher 的 id, admin 为 0
    QString refText;        ///< 展示用, 如 "2021001-王小明" / "T001-张伟"
    bool active = true;     ///< status == 1
    QString createdAt;
};
