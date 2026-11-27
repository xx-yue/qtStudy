#pragma once

#include <QWidget>

#include "models/User.h"

class QLabel;
class QStandardItemModel;
class QTableView;
class PaginationBar;

/**
 * @brief 我的选课页面（界面层, 仅 student 可见）
 *
 * 展示当前登录学生选修的全部课程 (含授课教师/期末成绩), 只读。
 */
class MyEnrollmentsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MyEnrollmentsWidget(const User &user, QWidget *parent = nullptr);

private:
    void refresh();

    User m_user;

    QLabel *m_summaryLabel;
    QTableView *m_table;
    QStandardItemModel *m_model;
    PaginationBar *m_pager;

    int m_total = 0;
};
