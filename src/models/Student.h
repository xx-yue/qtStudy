#pragma once

#include <QDate>     // 入学日期字段类型
#include <QString>   // 学号/姓名/班级/电话等文本字段类型

/**
 * @brief 学生实体（对应 student 表, 含班级名称冗余展示）
 */
struct Student
{
    int id = 0;
    QString studentNo;       ///< 学号 (前四位 = 入学年级)
    QString name;
    QString gender;          ///< 男 / 女
    int classId = 0;
    QString className;       ///< 仅查询展示用, 写库时以 classId 为准
    QString phone;
    QDate enrollmentDate;    ///< 入学日期

    /// 由学号前四位推算年级, 如 2021001 -> "2021级"
    QString grade() const { return studentNo.left(4) + QStringLiteral("级"); }
};
