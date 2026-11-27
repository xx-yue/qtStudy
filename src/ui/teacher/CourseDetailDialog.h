#pragma once

#include <QDialog>

#include "models/Course.h"

class QLabel;
class QStandardItemModel;
class QTableView;

/**
 * @brief 课程名单对话框（界面层, 教师端"我的课程"使用）
 *
 * 两种模式: 选课人员名单 / 不及格名单
 */
class CourseDetailDialog : public QDialog
{
    Q_OBJECT

public:
    enum Mode { EnrolledList, FailList };

    explicit CourseDetailDialog(const Course &course, Mode mode,
                                QWidget *parent = nullptr);

private:
    void loadEnrolledList();
    void loadFailList();

    Course m_course;
    Mode m_mode;

    QLabel *m_infoLabel;
    QTableView *m_table;
    QStandardItemModel *m_model;
};
