#pragma once

#include <QDialog>          // 本类继承 QDialog(模态录入窗口)
#include <QDate>            // examDate() 返回值类型
#include "models/ScoreRecord.h"  // 正在录入的成绩记录

class QDateEdit;   // 前向声明: 考试日期控件
class QLineEdit;   // 前向声明: 成绩输入框
class QLabel;      // 前向声明: 学生/课程上下文说明

/**
 * @brief 录入/修改成绩对话框（界面层）
 */
class ScoreEditDialog : public QDialog
{
    Q_OBJECT

public:
    /// 构造录入窗口 (record 为选中行的成绩记录)
    explicit ScoreEditDialog(const ScoreRecord &record, QWidget *parent = nullptr);

    /// 保存时是否录入分数 (false = 留空恢复"待录入")
    bool hasValue() const { return m_hasValue; }

    /// 保存的分数
    double value() const { return m_value; }

    /// 保存的考试日期
    QDate examDate() const { return m_date; }

private slots:
    /// 点击"保存": 校验分数范围后回填结果并关闭窗口
    void onAccepted();

private:
    ScoreRecord m_record;      ///< 正在录入的成绩记录
    bool m_hasValue = false;   ///< 保存结果: 是否录入分数
    double m_value = 0;        ///< 保存结果: 分数
    QDate m_date;              ///< 保存结果: 考试日期

    QLineEdit *m_valueEdit;    ///< 分数输入框(留空=未录入)
    QDateEdit *m_dateEdit;     ///< 考试日期控件
};
