#pragma once

#include <QDialog>      // 本类继承 QDialog(模态名单窗口)
#include "models/Course.h"  // 正在查看的课程

class QLabel;               // 前向声明: 人数统计标签
class QStandardItemModel;   // 前向声明: 名单表格数据模型
class QTableView;           // 前向声明: 名单表格

/**
 * @brief 课程名单对话框（界面层, 教师端"我的课程"使用）
 *
 * 两种模式: 选课人员名单 / 不及格名单
 */
class CourseDetailDialog : public QDialog
{
    Q_OBJECT

public:
    /// 名单模式枚举
    enum Mode { EnrolledList, FailList };

    /// 构造对话框 (course 为正在查看的课程, mode 决定加载哪种名单)
    explicit CourseDetailDialog(const Course &course, Mode mode,
                                QWidget *parent = nullptr);

private:
    void loadEnrolledList();   ///< 加载选课人员名单
    void loadFailList();       ///< 加载不及格名单

    Course m_course;           ///< 正在查看的课程
    Mode m_mode;               ///< 名单模式

    QLabel *m_infoLabel;       ///< 人数统计标签
    QTableView *m_table;       ///< 名单表格视图
    QStandardItemModel *m_model;  ///< 名单表格数据模型
};
