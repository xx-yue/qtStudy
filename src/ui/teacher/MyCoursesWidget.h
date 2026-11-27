#pragma once

#include <QWidget>

#include "models/User.h"

class QPushButton;
class QLabel;
class QStandardItemModel;
class QTableView;
class PaginationBar;

/**
 * @brief 我的课程页面（界面层, 仅 teacher 可见）
 *
 * 展示当前登录教师授课的全部课程 (含平均分/不及格人数统计),
 * 支持查看选课人员名单与不及格名单, 只读。
 */
class MyCoursesWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MyCoursesWidget(const User &user, QWidget *parent = nullptr);

private slots:
    void onViewEnrolledClicked();     ///< 查看选课人员名单
    void onViewFailClicked();         ///< 查看不及格名单
    void onSelectionChanged();

private:
    void refresh();
    int  selectedCourseId() const;

    User m_user;

    QLabel *m_summaryLabel;
    QTableView *m_table;
    QStandardItemModel *m_model;
    PaginationBar *m_pager;
    QPushButton *m_enrolledButton;
    QPushButton *m_failButton;

    int m_total = 0;
};
