#pragma once

#include <QWidget>

#include "models/Course.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QStandardItemModel;
class QTableView;
class PaginationBar;

/**
 * @brief 课程管理页面（界面层, 仅 admin 可见）
 */
class CourseManagementWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CourseManagementWidget(QWidget *parent = nullptr);

private slots:
    void onSearchClicked();
    void onResetClicked();
    void onAddClicked();
    void onEditClicked();
    void onDeleteClicked();
    void onSelectionChanged();

private:
    void refresh();
    int  selectedCourseId() const;

    QLineEdit *m_keywordEdit;
    QTableView *m_table;
    QStandardItemModel *m_model;
    PaginationBar *m_pager;
    QPushButton *m_addButton;
    QPushButton *m_editButton;
    QPushButton *m_deleteButton;

    int m_total = 0;
};
