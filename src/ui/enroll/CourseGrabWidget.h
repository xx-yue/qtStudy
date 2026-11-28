#pragma once

#include <QWidget>

#include "models/User.h"

class QLabel;
class QPushButton;
class QStandardItemModel;
class QTableView;
class PaginationBar;

/**
 * @brief 选课中心页面（界面层, 仅 student 可见）
 *
 * 展示全部课程 (容量/已选/状态), 学生一键抢课。
 * 并发安全: 抢课走事务 + SELECT ... FOR UPDATE 行锁, 不会超过课程容量。
 */
class CourseGrabWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CourseGrabWidget(const User &user, QWidget *parent = nullptr);

private slots:
    void onGrabClicked();
    void onSelectionChanged();

private:
    void refresh();
    int  selectedRowState() const;   ///< 当前选中行的状态: 0可抢 1已满 2已选修, -1未选中

    User m_user;

    QLabel *m_summaryLabel;
    QTableView *m_table;
    QStandardItemModel *m_model;
    PaginationBar *m_pager;
    QPushButton *m_grabButton;

    int m_total = 0;
};
