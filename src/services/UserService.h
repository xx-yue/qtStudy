#pragma once

#include <QString>        // 登录名/密码/错误信息等文本类型
#include "models/User.h"  // 登录成功后回填的 User 实体

/**
 * @brief 用户认证服务（业务逻辑层，不含任何 UI）
 */
class UserService
{
public:
    /**
     * @brief 登录校验
     * @param username 登录名
     * @param password 明文密码（内部做 SHA256 后比对数据库）
     * @param out      登录成功时回填用户信息
     * @param error    失败原因（用户不存在/密码错误/账号禁用）
     * @return 是否登录成功
     */
    static bool login(const QString &username, const QString &password,
                      User *out, QString *error);
};
