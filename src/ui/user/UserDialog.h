#pragma once

#include <QDialog>       // 本类继承 QDialog(模态表单窗口)
#include "models/SysUser.h"  // 编辑的系统用户实体

class QComboBox;   // 前向声明: 角色/关联对象下拉框
class QLineEdit;   // 前向声明: 用户名/密码/姓名输入框

/**
 * @brief 新增/编辑系统用户对话框（界面层）
 */
class UserDialog : public QDialog
{
    Q_OBJECT

public:
    /// 构造对话框 (user.id == 0 为新增模式, 否则为编辑模式)
    explicit UserDialog(const SysUserRecord &user, QWidget *parent = nullptr);

    /// 用户点击确定后的最终数据
    SysUserRecord user() const { return m_user; }

    /// 新增模式下的初始密码 (编辑模式为空)
    QString password() const { return m_password; }

private slots:
    void onAccepted();      ///< 点击"保存": 校验后回填结果并关闭窗口
    void onRoleChanged();   /// 角色切换: 重新加载可关联人员下拉

private:
    void reloadPersonOptions();   ///< 按当前角色加载关联人员选项

    SysUserRecord m_user;    ///< 初始数据, onAccepted 时回填为编辑结果
    bool m_isAddMode = true; ///< true=新增, false=编辑
    QString m_password;      ///< 新增模式设置的初始密码(明文, 由服务层加密)

    QLineEdit *m_usernameEdit;    ///< 用户名输入框(编辑模式禁用)
    QLineEdit *m_passwordEdit;    ///< 仅新增模式显示
    QLineEdit *m_nameEdit;        ///< 真实姓名输入框
    QComboBox *m_roleCombo;       ///< 角色下拉 (userData: admin/teacher/student)
    QComboBox *m_personCombo;     ///< 关联对象下拉 (userData = refId, admin 角色时隐藏)
};
