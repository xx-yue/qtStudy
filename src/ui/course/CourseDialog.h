#pragma once

#include <QDialog>      // 本类继承 QDialog(模态表单窗口)
#include "models/Course.h"  // 编辑的课程实体

class QComboBox;        // 前向声明: 授课教师下拉框
class QDoubleSpinBox;   // 前向声明: 学分输入控件
class QLineEdit;        // 前向声明: 编号/名称/学期输入框
class QSpinBox;         // 前向声明: 学时/容量输入控件

/**
 * @brief 新增/编辑课程对话框（界面层）
 */
class CourseDialog : public QDialog
{
    Q_OBJECT

public:
    /// fixedTeacherId > 0 时锁定授课教师为该教师 (教师端创建自己的课程), admin 传 0
    explicit CourseDialog(const Course &course, int fixedTeacherId = 0,
                          QWidget *parent = nullptr);

    /// 用户点击确定后的最终数据
    Course course() const { return m_course; }

private slots:
    /// 点击"保存": 校验非空后回填 m_course 并关闭窗口
    void onAccepted();

private:
    Course m_course;           ///< 初始数据, onAccepted 时回填为编辑结果
    int m_fixedTeacherId = 0;  ///< >0 = 教师端模式, 锁定授课教师为自己

    QLineEdit *m_noEdit;           ///< 课程编号输入框
    QLineEdit *m_nameEdit;         ///< 课程名称输入框
    QDoubleSpinBox *m_creditSpin;  ///< 学分输入控件
    QSpinBox *m_hoursSpin;         ///< 学时输入控件
    QComboBox *m_teacherCombo;     ///< 授课教师下拉框 (userData = teacherId, 第一项"未分配")
    QLineEdit *m_semesterEdit;     ///< 开课学期输入框
    QSpinBox *m_capacitySpin;      ///< 课程容量输入控件
};
