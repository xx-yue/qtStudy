#pragma once

#include <QDate>     // 考试日期字段类型
#include <QString>   // 学号/姓名/课程名等文本字段类型

/**
 * @brief 成绩记录实体（score 表 + 关联学生/课程信息）
 */
struct ScoreRecord
{
    int id = 0;              ///< score.id
    int studentId = 0;
    int courseId = 0;
    QString studentNo;
    QString studentName;
    QString className;
    QString courseNo;
    QString courseName;
    QString examType;        ///< 期中 / 期末 / 补考
    bool hasValue = false;   ///< false = 未录入 (score_value IS NULL)
    double value = 0;
    QDate examDate;

    /// 表格展示: 未录入显示 "待录入"
    QString valueText() const
    {
        return hasValue ? QString::number(value, 'f', 1)
                        : QStringLiteral("待录入");
    }

    /// 由学号前四位推算年级
    QString grade() const { return studentNo.left(4) + QStringLiteral("级"); }
};
