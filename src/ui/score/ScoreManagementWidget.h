#pragma once

#include <QWidget>               // 本类继承 QWidget(嵌入主窗口)
#include "models/ScoreRecord.h"  // 表格行数据实体
#include "models/User.h"         // 按登录角色复用
#include "services/ScoreService.h"  // RecordStatus 枚举供状态下拉框使用

class QComboBox;            // 前向声明: 课程/年级/考试/状态下拉框
class QLineEdit;            // 前向声明: 学号/姓名查询框
class QPushButton;          // 前向声明: 查询/录入按钮
class QStandardItemModel;   // 前向声明: 表格数据模型
class QTableView;           // 前向声明: 成绩表格
class PaginationBar;        // 前向声明: 公共分页组件

/**
 * @brief 成绩管理页面（界面层, 按角色复用）
 *
 *   admin   : 全库成绩查询 + 录入/修改
 *   teacher : 本人授课课程的成绩录入/修改
 *   student : 本人成绩只读查看
 */
class ScoreManagementWidget : public QWidget
{
    Q_OBJECT

public:
    /// 构造页面 (user 决定数据范围与可编辑性)
    explicit ScoreManagementWidget(const User &user, QWidget *parent = nullptr);

private slots:
    void onSearchClicked();      ///< 条件查询, 回到第 1 页
    void onResetClicked();       ///< 清空全部查询条件
    void onEditClicked();        ///< 录入/修改选中行成绩 (双击行同效)
    void onSelectionChanged();   ///< 选中行变化: 控制录入按钮可用性

private:
    void refresh();              ///< 按当前条件 + 当前页码重新查询并刷新表格
    int  selectedScoreId() const;  ///< 取选中行挂载的 score.id

    User m_user;                 ///< 当前登录用户(决定数据范围)
    bool m_canEdit = false;      ///< student 只读

    // 查询条件
    QLineEdit *m_noEdit;         ///< 学号模糊查询框
    QLineEdit *m_nameEdit;       ///< 姓名模糊查询框
    QComboBox *m_courseCombo;    ///< 课程下拉 (userData = courseId, 0=全部)
    QComboBox *m_gradeCombo;     ///< 年级下拉
    QComboBox *m_examCombo;      ///< 考试类型下拉
    QComboBox *m_statusCombo;    ///< 录入状态下拉

    // 表格
    QTableView *m_table;         ///< 成绩表格视图
    QStandardItemModel *m_model; ///< 表格数据模型

    // 公共分页组件 (页码/每页条数的唯一数据源)
    PaginationBar *m_pager;

    // 操作按钮
    QPushButton *m_editButton;   ///< 录入成绩按钮(student 隐藏)

    int m_total = 0;             ///< 最近一次查询的总记录数
};
