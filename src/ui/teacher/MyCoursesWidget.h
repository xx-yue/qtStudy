#pragma once

#include <QWidget>     // 本类继承 QWidget(嵌入主窗口)
#include "models/User.h"   // 登录教师信息(决定展示谁的课程)

class QPushButton;          // 前向声明: 新建课程/名单按钮
class QLabel;               // 前向声明: 概要信息标签
class QStandardItemModel;   // 前向声明: 表格数据模型
class QTableView;           // 前向声明: 课程表格
class PaginationBar;        // 前向声明: 公共分页组件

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
    /// 构造页面 (user.refId 即教师表 id, 决定展示谁的课程)
    explicit MyCoursesWidget(const User &user, QWidget *parent = nullptr);

private slots:
    void onViewEnrolledClicked();     ///< 查看选课人员名单
    void onViewFailClicked();         ///< 查看不及格名单
    void onSelectionChanged();        ///< 选中行变化: 控制两个名单按钮可用性

private:
    void refresh();                   ///< 按当前页码查询课程+统计并刷新表格
    int  selectedCourseId() const;    ///< 取选中行挂载的课程 id

    User m_user;                      ///< 当前登录教师

    QLabel *m_summaryLabel;           ///< 概要信息("共授课 X 门")
    QTableView *m_table;              ///< 课程表格视图
    QStandardItemModel *m_model;      ///< 表格数据模型
    PaginationBar *m_pager;           ///< 公共分页组件
    QPushButton *m_enrolledButton;    ///< 选课名单按钮
    QPushButton *m_failButton;        ///< 不及格名单按钮

    int m_total = 0;                  ///< 最近一次查询的课程总数
};
