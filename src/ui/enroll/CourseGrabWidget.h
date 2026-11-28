#pragma once

#include <QWidget>     // 本类继承 QWidget(嵌入主窗口)
#include "models/User.h"   // 登录学生信息(refId 关联 student.id)

class QLabel;               // 前向声明: 概要信息标签
class QPushButton;          // 前向声明: 抢课按钮
class QStandardItemModel;   // 前向声明: 课程列表数据模型
class QTableView;           // 前向声明: 课程列表表格
class PaginationBar;        // 前向声明: 公共分页组件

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
    /// 构造页面 (user.refId 即学生表 id, 抢课以此身份执行)
    explicit CourseGrabWidget(const User &user, QWidget *parent = nullptr);

private slots:
    void onGrabClicked();       ///< 抢选中的课程 (按钮或双击触发)
    void onSelectionChanged();  ///< 选中行变化: 仅"可抢"状态允许点抢课按钮

private:
    void refresh();             ///< 查询全部课程状态并刷新表格与概要信息
    int  selectedRowState() const;   ///< 当前选中行的状态: 0可抢 1已满 2已选修, -1未选中

    User m_user;                  ///< 当前登录学生

    QLabel *m_summaryLabel;       ///< 概要信息("其中 X 门可以抢")
    QTableView *m_table;          ///< 课程列表表格
    QStandardItemModel *m_model;  ///< 表格数据模型
    PaginationBar *m_pager;       ///< 公共分页组件
    QPushButton *m_grabButton;    ///< 抢课按钮

    int m_total = 0;              ///< 最近一次查询的课程总数
};
