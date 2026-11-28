#include "UserDialog.h"

#include <QComboBox>     // 创建角色/关联对象下拉框
#include <QFormLayout>   // 表单布局
#include <QHBoxLayout>   // 按钮行的水平布局
#include <QLineEdit>     // 创建用户名/密码/姓名输入框
#include <QMessageBox>   // 校验失败弹窗提示
#include <QPushButton>   // 保存/取消按钮
#include <QVBoxLayout>   // 主垂直布局

#include "services/UserManageService.h"   // 加载关联人员选项

/**
 * @brief 构造用户表单: 新增/编辑模式回填, 角色切换联动关联人员
 */
UserDialog::UserDialog(const SysUserRecord &user, QWidget *parent)
    : QDialog(parent)
    , m_user(user)
    , m_isAddMode(user.id == 0)
{
    setWindowTitle(m_isAddMode ? QStringLiteral("新增用户")
                               : QStringLiteral("编辑用户"));
    setMinimumWidth(380);

    m_usernameEdit = new QLineEdit(m_user.username, this);
    m_usernameEdit->setPlaceholderText(QStringLiteral("登录名, 如 teacher2"));
    if (!m_isAddMode)
        m_usernameEdit->setEnabled(false);   // 用户名不可改

    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setPlaceholderText(QStringLiteral("初始密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setVisible(m_isAddMode);

    m_nameEdit = new QLineEdit(m_user.realName, this);

    m_roleCombo = new QComboBox(this);
    m_roleCombo->addItem(QStringLiteral("管理员"), QStringLiteral("admin"));
    m_roleCombo->addItem(QStringLiteral("教师"),   QStringLiteral("teacher"));
    m_roleCombo->addItem(QStringLiteral("学生"),   QStringLiteral("student"));

    m_personCombo = new QComboBox(this);

    auto *form = new QFormLayout;
    form->addRow(QStringLiteral("用户名:"), m_usernameEdit);
    if (m_isAddMode)
        form->addRow(QStringLiteral("密    码:"), m_passwordEdit);
    form->addRow(QStringLiteral("真实姓名:"), m_nameEdit);
    form->addRow(QStringLiteral("角    色:"), m_roleCombo);
    form->addRow(QStringLiteral("关联对象:"), m_personCombo);

    auto *okButton = new QPushButton(QStringLiteral("保 存"), this);
    okButton->setDefault(true);
    auto *cancelButton = new QPushButton(QStringLiteral("取 消"), this);
    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(okButton);
    buttonLayout->addWidget(cancelButton);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(form);
    mainLayout->addLayout(buttonLayout);

    connect(okButton, &QPushButton::clicked, this, &UserDialog::onAccepted);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_roleCombo, &QComboBox::currentIndexChanged,
            this, &UserDialog::onRoleChanged);

    // 编辑模式回填 (触发 onRoleChanged 加载关联人员后选中)
    if (!m_isAddMode) {
        const int roleIndex = m_roleCombo->findData(m_user.role);
        m_roleCombo->setCurrentIndex(roleIndex < 0 ? 0 : roleIndex);
    } else {
        onRoleChanged();
    }
}

/**
 * @brief 角色切换: 重新加载关联人员下拉并选中已关联的人员
 */
void UserDialog::onRoleChanged()
{
    reloadPersonOptions();
    // 编辑模式: 选中已关联的人员
    for (int i = 0; i < m_personCombo->count(); ++i) {
        if (m_personCombo->itemData(i).toInt() == m_user.refId) {
            m_personCombo->setCurrentIndex(i);
            break;
        }
    }
}

/**
 * @brief 按当前角色加载关联人员下拉 (admin 无需关联, 禁用该下拉)
 */
void UserDialog::reloadPersonOptions()
{
    m_personCombo->clear();
    const QString role = m_roleCombo->currentData().toString();
    if (role == QLatin1String("admin")) {
        m_personCombo->addItem(QStringLiteral("(管理员无需关联)"), 0);
        m_personCombo->setEnabled(false);
        return;
    }
    m_personCombo->setEnabled(true);
    QString error;
    const auto options = UserManageService::personOptions(role, &error);
    for (const auto &opt : options)
        m_personCombo->addItem(opt.second, opt.first);
}

/**
 * @brief 保存前校验: 用户名/姓名非空 + 新增必须有初始密码, 通过后回填并关闭
 */
void UserDialog::onAccepted()
{
    const QString username = m_usernameEdit->text().trimmed();
    const QString realName = m_nameEdit->text().trimmed();
    if (username.isEmpty() || realName.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("用户名和真实姓名不能为空"));
        return;
    }
    if (m_isAddMode) {
        m_password = m_passwordEdit->text();
        if (m_password.isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("提示"),
                                 QStringLiteral("请设置初始密码"));
            return;
        }
    }

    m_user.username = username;
    m_user.realName = realName;
    m_user.role     = m_roleCombo->currentData().toString();
    m_user.refId    = m_personCombo->currentData().toInt();
    m_user.refText  = m_personCombo->currentText();
    accept();
}
