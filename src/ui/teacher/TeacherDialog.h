#pragma once

#include <QDialog>

#include "models/Teacher.h"

class QComboBox;
class QLineEdit;

/**
 * @brief 新增/编辑教师对话框（界面层）
 */
class TeacherDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TeacherDialog(const Teacher &teacher, QWidget *parent = nullptr);

    Teacher teacher() const { return m_teacher; }

private slots:
    void onAccepted();

private:
    Teacher m_teacher;

    QLineEdit *m_noEdit;
    QLineEdit *m_nameEdit;
    QComboBox *m_genderCombo;
    QLineEdit *m_titleEdit;
    QLineEdit *m_phoneEdit;
};
