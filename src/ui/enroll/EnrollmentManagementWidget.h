#pragma once

#include <QWidget>   // 本类继承 QWidget(嵌入主窗口)

class QComboBox;            // 前向声明: 课程选择下拉
class QLabel;               // 前向声明: 已选人数标签
class QPushButton;          // 前向声明: 添加/移除选课按钮
class QStandardItemModel;   // 前向声明: 选课列表数据模型
class QTableView;           // 前向声明: 选课列表表格
class PaginationBar;        // 前向声明: 公共分页组件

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
    /// 构造页面: 加载课程下拉并完成首次加载
    explicit EnrollmentManagementWidget(QWidget *parent = nullptr);

private slots:
    void onCourseChanged();       ///< 切换课程: 回第 1 页并刷新名单
    void onAddClicked();          ///< 添加选课 (弹出选择学生对话框)
    void onWithdrawClicked();     ///< 移除选中行的选课 (二次确认)
    void onSelectionChanged();    ///< 选中行变化: 控制移除按钮可用性

private:
    void refresh();               ///< 按当前课程 + 页码查询选课名单并刷新表格
    int  selectedEnrollmentId() const;  ///< 取选中行挂载的 student_course.id

    QComboBox *m_courseCombo;     ///< 课程选择下拉
    QLabel *m_courseInfoLabel;    ///< "已选 X 人"标签
    QTableView *m_table;          ///< 选课学生表格
    QStandardItemModel *m_model;  ///< 表格数据模型
    PaginationBar *m_pager;       ///< 公共分页组件
    QPushButton *m_addButton;     ///< 添加选课按钮
    QPushButton *m_withdrawButton;  ///< 移除选课按钮

    int m_total = 0;              ///< 当前课程选课总人数
};
