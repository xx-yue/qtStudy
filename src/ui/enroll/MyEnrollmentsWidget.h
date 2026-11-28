#pragma once

#include <QWidget>     // 本类继承 QWidget(嵌入主窗口)
#include "models/User.h"   // 登录学生信息(refId 关联 student.id)

class QLabel;               // 前向声明: 概要信息标签
class QStandardItemModel;   // 前向声明: 表格数据模型
class QTableView;           // 前向声明: 选课表格
class PaginationBar;        // 前向声明: 公共分页组件

/**
 * @brief 我的选课页面（界面层, 仅 student 可见）
 *
 * 展示当前登录学生选修的全部课程 (含授课教师/期末成绩), 只读。
 */
class MyEnrollmentsWidget : public QWidget
{
    Q_OBJECT

public:
    /// 构造页面 (user.refId 即学生表 id, 决定展示谁的选课)
    explicit MyEnrollmentsWidget(const User &user, QWidget *parent = nullptr);

private:
    void refresh();   ///< 按当前页码查询我的选课并刷新表格与概要信息

    User m_user;                  ///< 当前登录学生

    QLabel *m_summaryLabel;       ///< 概要信息(总学分/已出成绩门数)
    QTableView *m_table;          ///< 选课课程表格
    QStandardItemModel *m_model;  ///< 表格数据模型
    PaginationBar *m_pager;       ///< 公共分页组件

    int m_total = 0;              ///< 最近一次查询的选课总数
};
