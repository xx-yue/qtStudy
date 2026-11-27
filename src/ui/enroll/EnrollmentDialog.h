#pragma once

#include <QDialog>

#include "models/Student.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QStandardItemModel;
class QTableView;

/**
 * @brief 添加选课对话框（界面层）：搜索未选课学生并选择
 */
class EnrollmentDialog : public QDialog
{
    Q_OBJECT

public:
    /// courseId = 要为其添加选课的课程
    explicit EnrollmentDialog(int courseId, QWidget *parent = nullptr);

    int selectedStudentId() const { return m_studentId; }

private slots:
    void onSearchClicked();
    void onAcceptClicked();

private:
    void refresh();

    int m_courseId = 0;
    int m_studentId = 0;

    QLineEdit *m_noEdit;
    QLineEdit *m_nameEdit;
    QComboBox *m_gradeCombo;
    QLabel *m_countLabel;
    QTableView *m_table;
    QStandardItemModel *m_model;
};
