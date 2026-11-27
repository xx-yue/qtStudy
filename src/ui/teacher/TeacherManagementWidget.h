#pragma once

#include <QWidget>

#include "models/Teacher.h"

class QComboBox;
class QLineEdit;
class QPushButton;
class QStandardItemModel;
class QTableView;
class PaginationBar;

/**
 * @brief 教师管理页面（界面层, 仅 admin 可见）
 */
class TeacherManagementWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TeacherManagementWidget(QWidget *parent = nullptr);

private slots:
    void onSearchClicked();
    void onResetClicked();
    void onAddClicked();
    void onEditClicked();
    void onDeleteClicked();
    void onSelectionChanged();

private:
    void refresh();
    int  selectedTeacherId() const;

    QLineEdit *m_noEdit;
    QLineEdit *m_nameEdit;
    QTableView *m_table;
    QStandardItemModel *m_model;
    PaginationBar *m_pager;
    QPushButton *m_addButton;
    QPushButton *m_editButton;
    QPushButton *m_deleteButton;

    int m_total = 0;
};
