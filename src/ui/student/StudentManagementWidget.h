#pragma once

#include <QWidget>

#include "models/Student.h"

class QComboBox;
class QLineEdit;
class QPushButton;
class QStandardItemModel;
class QTableView;
class PaginationBar;

/**
 * @brief 学生管理页面（界面层）
 *
 * 功能: 分页表格 + 学号/姓名模糊查询 + 年级下拉筛选 + 增删改
 */
class StudentManagementWidget : public QWidget
{
    Q_OBJECT

public:
    explicit StudentManagementWidget(QWidget *parent = nullptr);

private slots:
    void onSearchClicked();        ///< 条件查询, 回到第 1 页
    void onResetClicked();         ///< 清空查询条件
    void onAddClicked();
    void onEditClicked();
    void onDeleteClicked();
    void onSelectionChanged();

private:
    void refresh();                ///< 按当前条件 + 当前页码重新查询并刷新表格
    int  selectedStudentId() const;

    // 查询条件区
    QLineEdit *m_noEdit;
    QLineEdit *m_nameEdit;
    QComboBox *m_gradeCombo;

    // 表格
    QTableView *m_table;
    QStandardItemModel *m_model;

    // 公共分页组件 (页码/每页条数的唯一数据源)
    PaginationBar *m_pager;

    // 操作按钮
    QPushButton *m_addButton;
    QPushButton *m_editButton;
    QPushButton *m_deleteButton;

    int m_total = 0;
};
