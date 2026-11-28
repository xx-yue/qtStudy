#pragma once

#include <QList>   // 返回的用户/人员选项列表容器
#include <QString> // 用户名/密码/错误信息等文本类型

#include "models/SysUser.h"  // 本服务操作的系统用户实体

/**
 * @brief 用户管理业务服务（业务逻辑层, 仅 admin 使用）
 */
class UserManageService
{
public:
    /// keyword 同时模糊匹配用户名与真实姓名; role 为空则不筛选
    static QList<SysUserRecord> query(const QString &keyword,
                                      const QString &role,
                                      int page, int pageSize,
                                      int *total, QString *error);

    /// 按角色列出可关联的人员 (id, "T001-张伟" / "2021001-王小明")
    static QList<QPair<int, QString>> personOptions(const QString &role, QString *error);

    /// 新增用户 (password 为明文, 内部 SHA256)
    static bool add(const QString &username, const QString &password,
                    const QString &realName, const QString &role,
                    int refId, QString *error);

    /// 编辑用户 (不改用户名与密码)
    static bool update(int id, const QString &realName,
                       const QString &role, int refId, QString *error);

    /// 重置密码 (password 为明文, 内部 SHA256)
    static bool resetPassword(int id, const QString &newPassword, QString *error);

    /// 启用/禁用账号 (禁用后该用户无法登录)
    static bool setStatus(int id, bool active, QString *error);

    /// 删除用户 (应禁止删除当前登录的 admin 自己)
    static bool remove(int id, QString *error);
};
