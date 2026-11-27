#pragma once

#include <QDialog>

#include "models/SysUser.h"

class QComboBox;
class QLineEdit;

/**
 * @brief 新增/编辑系统用户对话框（界面层）
 */
class UserDialog : public QDialog
{
    Q_OBJECT

public:
    explicit UserDialog(const SysUserRecord &user, QWidget *parent = nullptr);

    SysUserRecord user() const { return m_user; }
    QString password() const { return m_password; }

private slots:
    void onAccepted();
    void onRoleChanged();

private:
    void reloadPersonOptions();

    SysUserRecord m_user;
    bool m_isAddMode = true;
    QString m_password;

    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit;    ///< 仅新增模式显示
    QLineEdit *m_nameEdit;
    QComboBox *m_roleCombo;       ///< userData: admin/teacher/student
    QComboBox *m_personCombo;     ///< userData = refId, admin 角色时隐藏
};
