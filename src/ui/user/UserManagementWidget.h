#pragma once

#include <QWidget>

#include "models/SysUser.h"
#include "services/UserManageService.h"

class QComboBox;
class QLineEdit;
class QPushButton;
class QStandardItemModel;
class QTableView;
class PaginationBar;

/**
 * @brief 用户管理页面（界面层, 仅 admin 可见）
 */
class UserManagementWidget : public QWidget
{
    Q_OBJECT

public:
    explicit UserManagementWidget(const SysUserRecord &currentUser,
                                  QWidget *parent = nullptr);

private slots:
    void onSearchClicked();
    void onResetClicked();
    void onAddClicked();
    void onEditClicked();
    void onResetPwdClicked();
    void onToggleStatusClicked();
    void onDeleteClicked();
    void onSelectionChanged();

private:
    void refresh();
    int  selectedUserId() const;
    QString roleText(const QString &role) const;

    SysUserRecord m_currentUser;     ///< 防止删除/禁用自己

    QLineEdit *m_keywordEdit;
    QComboBox *m_roleCombo;
    QTableView *m_table;
    QStandardItemModel *m_model;
    PaginationBar *m_pager;
    QPushButton *m_addButton;
    QPushButton *m_editButton;
    QPushButton *m_resetPwdButton;
    QPushButton *m_toggleButton;
    QPushButton *m_deleteButton;

    int m_total = 0;
};
