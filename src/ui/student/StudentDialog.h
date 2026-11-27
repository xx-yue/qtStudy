#pragma once

#include <QDialog>

#include "models/Student.h"

class QComboBox;
class QDateEdit;
class QLineEdit;

/**
 * @brief 新增/编辑学生对话框（界面层）
 */
class StudentDialog : public QDialog
{
    Q_OBJECT

public:
    /// mode: 空学生 = 新增, 带数据学生 = 编辑
    explicit StudentDialog(const Student &student, QWidget *parent = nullptr);

    /// 用户点击确定后的最终数据
    Student student() const { return m_student; }

private slots:
    void onAccepted();

private:
    Student m_student;       ///< 初始数据, onAccepted 时回填为编辑结果
    bool m_isAddMode = true;

    QLineEdit *m_noEdit;
    QLineEdit *m_nameEdit;
    QComboBox *m_genderCombo;
    QComboBox *m_classCombo;     ///< userData = classId
    QLineEdit *m_phoneEdit;
    QDateEdit *m_dateEdit;
};
