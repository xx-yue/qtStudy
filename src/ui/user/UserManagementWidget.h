#pragma once

#include <QWidget>                  // 本类继承 QWidget(嵌入主窗口)
#include "models/SysUser.h"         // 表格行数据实体 + 当前登录账号
#include "services/UserManageService.h"  // RecordStatus 等业务接口声明

class QComboBox;            // 前向声明: 角色筛选下拉
class QLineEdit;            // 前向声明: 关键字查询框
class QPushButton;          // 前向声明: 查询/增删改/重置密码/启停按钮
class QStandardItemModel;   // 前向声明: 表格数据模型
class QTableView;           // 前向声明: 用户表格
class PaginationBar;        // 前向声明: 公共分页组件

/**
 * @brief 用户管理页面（界面层, 仅 admin 可见）
 */
class UserManagementWidget : public QWidget
{
    Q_OBJECT

public:
    /// 构造页面 (currentUser 为登录账号, 用于禁止删除/禁用自己)
    explicit UserManagementWidget(const SysUserRecord &currentUser,
                                  QWidget *parent = nullptr);

private slots:
    void onSearchClicked();        ///< 条件查询, 回到第 1 页
    void onResetClicked();         ///< 清空查询条件
    void onAddClicked();           ///< 新增用户 (弹出表单对话框)
    void onEditClicked();          ///< 编辑选中行用户
    void onResetPwdClicked();      ///< 重置选中用户密码 (输入新密码)
    void onToggleStatusClicked();  ///< 启用/禁用选中用户
    void onDeleteClicked();        ///< 删除选中用户 (二次确认)
    void onSelectionChanged();     ///< 选中行变化: 控制按钮可用性

private:
    void refresh();                ///< 按当前条件 + 当前页码重新查询并刷新表格
    int  selectedUserId() const;   ///< 取选中行挂载的数据库 id
    QString roleText(const QString &role) const;  ///< 角色英文转中文显示

    SysUserRecord m_currentUser;     ///< 当前登录账号(防止删除/禁用自己)

    QLineEdit *m_keywordEdit;      ///< 关键字查询框(用户名/姓名)
    QComboBox *m_roleCombo;        ///< 角色筛选下拉
    QTableView *m_table;           ///< 用户表格视图
    QStandardItemModel *m_model;   ///< 表格数据模型
    PaginationBar *m_pager;        ///< 公共分页组件
    QPushButton *m_addButton;      ///< 新增按钮
    QPushButton *m_editButton;     ///< 编辑按钮
    QPushButton *m_resetPwdButton; ///< 重置密码按钮
    QPushButton *m_toggleButton;   ///< 启用/禁用按钮
    QPushButton *m_deleteButton;   ///< 删除按钮

    int m_total = 0;               ///< 最近一次查询的总记录数
};
