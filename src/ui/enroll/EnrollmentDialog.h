#pragma once

#include <QDialog>       // 本类继承 QDialog(模态选课窗口)
#include "models/Student.h"  // 列表中的学生实体

class QComboBox;            // 前向声明: 年级筛选下拉
class QLabel;               // 前向声明: 人数统计标签
class QLineEdit;            // 前向声明: 学号/姓名查询框
class QStandardItemModel;   // 前向声明: 学生列表数据模型
class QTableView;           // 前向声明: 学生列表表格

/**
 * @brief 添加选课对话框（界面层）：搜索未选课学生并选择
 */
class EnrollmentDialog : public QDialog
{
    Q_OBJECT

public:
    /// 构造对话框 (courseId = 要为其添加选课的课程)
    explicit EnrollmentDialog(int courseId, QWidget *parent = nullptr);

    /// 确认后选中的学生 id (未选中为 0)
    int selectedStudentId() const { return m_studentId; }

private slots:
    void onSearchClicked();    ///< 按条件重新搜索未选课学生
    void onAcceptClicked();    ///< 确认选课: 取选中学生并关闭窗口

private:
    void refresh();            ///< 查询未选课学生并填充列表

    int m_courseId = 0;        ///< 正在添加选课的课程 id
    int m_studentId = 0;       ///< 确认后选中的学生 id

    QLineEdit *m_noEdit;            ///< 学号模糊查询框
    QLineEdit *m_nameEdit;          ///< 姓名模糊查询框
    QComboBox *m_gradeCombo;        ///< 年级筛选下拉
    QLabel *m_countLabel;           ///< "未选该课程的学生共 X 人"
    QTableView *m_table;            ///< 未选课学生列表
    QStandardItemModel *m_model;    ///< 列表数据模型
};
