#pragma once

#include <QDialog>

#include "models/Course.h"

class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QSpinBox;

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

    Course course() const { return m_course; }

private slots:
    void onAccepted();

private:
    Course m_course;
    int m_fixedTeacherId = 0;

    QLineEdit *m_noEdit;
    QLineEdit *m_nameEdit;
    QDoubleSpinBox *m_creditSpin;
    QSpinBox *m_hoursSpin;
    QComboBox *m_teacherCombo;    ///< userData = teacherId, 第一项 "未分配"(0)
    QLineEdit *m_semesterEdit;
    QSpinBox *m_capacitySpin;     ///< 课程容量
};
