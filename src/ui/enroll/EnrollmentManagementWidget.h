#pragma once

#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QStandardItemModel;
class QTableView;
class PaginationBar;

/**
 * @brief 选课管理页面（界面层, 仅 admin 可见）
 *
 * 左侧选择课程, 右侧查看/维护该课程的选课学生。
 * 选课/退课的联动 (人数、自动成绩记录) 由数据库触发器完成。
 */
class EnrollmentManagementWidget : public QWidget
{
    Q_OBJECT

public:
    explicit EnrollmentManagementWidget(QWidget *parent = nullptr);

private slots:
    void onCourseChanged();
    void onAddClicked();
    void onWithdrawClicked();
    void onSelectionChanged();

private:
    void refresh();
    int  selectedEnrollmentId() const;

    QComboBox *m_courseCombo;
    QLabel *m_courseInfoLabel;
    QTableView *m_table;
    QStandardItemModel *m_model;
    PaginationBar *m_pager;
    QPushButton *m_addButton;
    QPushButton *m_withdrawButton;

    int m_total = 0;
};
