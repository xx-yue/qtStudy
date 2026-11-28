#pragma once

#include <QDialog>        // 本类继承 QDialog(模态表单窗口)
#include "models/Teacher.h"  // 编辑的教师实体

class QComboBox;   // 前向声明: 性别下拉框
class QLineEdit;   // 前向声明: 工号/姓名/职称/电话输入框

/**
 * @brief 新增/编辑教师对话框（界面层）
 */
class TeacherDialog : public QDialog
{
    Q_OBJECT

public:
    /// 构造对话框 (teacher.id == 0 为新增模式, 否则为编辑模式)
    explicit TeacherDialog(const Teacher &teacher, QWidget *parent = nullptr);

    /// 用户点击确定后的最终数据
    Teacher teacher() const { return m_teacher; }

private slots:
    /// 点击"保存": 校验非空后回填 m_teacher 并关闭窗口
    void onAccepted();

private:
    Teacher m_teacher;           ///< 初始数据, onAccepted 时回填为编辑结果

    QLineEdit *m_noEdit;         ///< 工号输入框
    QLineEdit *m_nameEdit;       ///< 姓名输入框
    QComboBox *m_genderCombo;    ///< 性别下拉框
    QLineEdit *m_titleEdit;      ///< 职称输入框
    QLineEdit *m_phoneEdit;      ///< 电话输入框
};
