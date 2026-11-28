#pragma once

#include <QDialog>       // 本类继承 QDialog(模态登录窗口)
#include "models/User.h" // 登录成功后保存的用户信息

class QLineEdit;   // 前向声明: 用户名/密码输入框成员

/**
 * @brief 登录对话框（界面层，只调用 UserService，不直接操作数据库）
 */
class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    /// 构造登录窗口
    explicit LoginDialog(QWidget *parent = nullptr);

    /// 登录成功后的用户信息 (供 main 传给主窗口)
    const User &user() const { return m_user; }

private slots:
    /// 点击"登录"或密码框回车: 校验并关闭窗口
    void onLoginClicked();

private:
    QLineEdit *m_usernameEdit;   ///< 用户名输入框
    QLineEdit *m_passwordEdit;   ///< 密码输入框(密文显示)
    User m_user;                 ///< 登录成功后的用户信息
};
