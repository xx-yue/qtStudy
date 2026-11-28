#pragma once

#include <QDialog>        // 本类继承 QDialog(模态表单窗口)
#include "models/Student.h"  // 编辑的学生实体

class QComboBox;   // 前向声明: 性别/班级下拉框
class QDateEdit;   // 前向声明: 入学日期控件
class QLineEdit;   // 前向声明: 学号/姓名/电话输入框

/**
 * @brief 新增/编辑学生对话框（界面层）
 */
class StudentDialog : public QDialog
{
    Q_OBJECT

public:
    /// 构造对话框 (student.id == 0 为新增模式, 否则为编辑模式)
    explicit StudentDialog(const Student &student, QWidget *parent = nullptr);

    /// 用户点击确定后的最终数据
    Student student() const { return m_student; }

private slots:
    /// 点击"保存": 校验非空与学号格式后回填 m_student 并关闭窗口
    void onAccepted();

private:
    Student m_student;       ///< 初始数据, onAccepted 时回填为编辑结果
    bool m_isAddMode = true; ///< true=新增, false=编辑

    QLineEdit *m_noEdit;         ///< 学号输入框
    QLineEdit *m_nameEdit;       ///< 姓名输入框
    QComboBox *m_genderCombo;    ///< 性别下拉框
    QComboBox *m_classCombo;     ///< 班级下拉框 (userData = classId)
    QLineEdit *m_phoneEdit;      ///< 电话输入框
    QDateEdit *m_dateEdit;       ///< 入学日期控件
};
