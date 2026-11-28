#pragma once

#include <QWidget>        // 本类继承 QWidget(嵌入主窗口)
#include "models/Teacher.h"  // 表格行数据实体

class QLineEdit;            // 前向声明: 工号/姓名查询框
class QPushButton;          // 前向声明: 查询/增删改按钮
class QStandardItemModel;   // 前向声明: 表格数据模型
class QTableView;           // 前向声明: 教师表格
class PaginationBar;        // 前向声明: 公共分页组件

/**
 * @brief 教师管理页面（界面层, 仅 admin 可见）
 */
class TeacherManagementWidget : public QWidget
{
    Q_OBJECT

public:
    /// 构造页面: 搭建查询区/表格/分页栏并完成首次加载
    explicit TeacherManagementWidget(QWidget *parent = nullptr);

private slots:
    void onSearchClicked();      ///< 条件查询, 回到第 1 页
    void onResetClicked();       ///< 清空查询条件
    void onAddClicked();         ///< 新增教师 (弹出表单对话框)
    void onEditClicked();        ///< 编辑选中行教师
    void onDeleteClicked();      ///< 删除选中行教师 (二次确认)
    void onSelectionChanged();   ///< 选中行变化: 控制编辑/删除按钮可用性

private:
    void refresh();              ///< 按当前条件 + 当前页码重新查询并刷新表格
    int  selectedTeacherId() const;  ///< 取选中行挂载的数据库 id

    QLineEdit *m_noEdit;          ///< 工号模糊查询框
    QLineEdit *m_nameEdit;        ///< 姓名模糊查询框
    QTableView *m_table;          ///< 教师表格视图
    QStandardItemModel *m_model;  ///< 表格数据模型
    PaginationBar *m_pager;       ///< 公共分页组件
    QPushButton *m_addButton;     ///< 新增按钮
    QPushButton *m_editButton;    ///< 编辑按钮
    QPushButton *m_deleteButton;  ///< 删除按钮

    int m_total = 0;              ///< 最近一次查询的总记录数
};
