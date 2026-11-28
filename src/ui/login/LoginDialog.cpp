#include "LoginDialog.h"

#include <QFormLayout>    // 用户名/密码两行的表单布局
#include <QHBoxLayout>    // 按钮行的水平布局
#include <QLabel>         // 窗口标题文字
#include <QLineEdit>      // 创建用户名/密码输入框
#include <QMessageBox>    // 登录失败弹窗提示
#include <QPushButton>    // 登录/退出按钮
#include <QVBoxLayout>    // 主垂直布局

#include "services/UserService.h"   // 登录校验(不直接操作数据库)

/**
 * @brief 构造登录窗口: 搭建标题/表单/按钮并连接信号
 */
LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("学生成绩管理系统 - 登录"));
    setFixedSize(360, 190);

    auto *titleLabel = new QLabel(QStringLiteral("学生成绩管理系统"), this);
    titleLabel->setStyleSheet(QStringLiteral(
        "font-size: 20px; font-weight: bold; color: #2c5aa0;"));
    titleLabel->setAlignment(Qt::AlignCenter);

    m_usernameEdit = new QLineEdit(this);
    m_usernameEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);

    auto *formLayout = new QFormLayout;
    formLayout->addRow(QStringLiteral("用户名:"), m_usernameEdit);
    formLayout->addRow(QStringLiteral("密    码:"), m_passwordEdit);

    auto *loginButton = new QPushButton(QStringLiteral("登 录"), this);
    loginButton->setDefault(true);
    auto *exitButton = new QPushButton(QStringLiteral("退 出"), this);
    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(loginButton);
    buttonLayout->addWidget(exitButton);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(titleLabel);
    mainLayout->addSpacing(8);
    mainLayout->addLayout(formLayout);
    mainLayout->addLayout(buttonLayout);

    connect(loginButton, &QPushButton::clicked,
            this, &LoginDialog::onLoginClicked);
    connect(exitButton, &QPushButton::clicked,
            this, &QDialog::reject);
    // 密码框回车直接登录
    connect(m_passwordEdit, &QLineEdit::returnPressed,
            this, &LoginDialog::onLoginClicked);

    // 开发阶段默认账号，方便联调
    m_usernameEdit->setText(QStringLiteral("admin"));
    m_passwordEdit->setText(QStringLiteral("admin123"));
}

/**
 * @brief 登录按钮/回车触发: 非空校验 -> UserService 校验 -> accept 关闭窗口
 */
void LoginDialog::onLoginClicked()
{
    const QString username = m_usernameEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("请输入用户名和密码"));
        return;
    }

    QString error;
    if (!UserService::login(username, password, &m_user, &error)) {
        QMessageBox::critical(this, QStringLiteral("登录失败"), error);
        m_passwordEdit->clear();
        m_passwordEdit->setFocus();
        return;
    }

    accept();
}
