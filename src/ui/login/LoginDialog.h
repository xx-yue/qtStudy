#pragma once

#include <QDialog>

#include "models/User.h"

class QLineEdit;

namespace Ui { }  // 占位: 手写代码构建界面, 不使用 .ui 文件

/**
 * @brief 登录对话框（界面层，只调用 UserService，不直接操作数据库）
 */
class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);

    /// 登录成功后的用户信息
    const User &user() const { return m_user; }

private slots:
    void onLoginClicked();

private:
    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit;
    User m_user;
};
