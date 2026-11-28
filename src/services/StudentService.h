#pragma once

#include <QList>   // 返回的学生列表容器
#include <QString> // 查询关键字/年级/错误信息等文本类型

#include "models/Student.h"  // 本服务操作的学生实体

/**
 * @brief 学生业务服务（业务逻辑层, 不含 UI）
 *
 * 支持按学号/姓名模糊查询 + 按年级(学号前四位)筛选, 手写 LIMIT/OFFSET 分页。
 */
class StudentService
{
public:
    /// 分页条件查询; total 回填符合条件的总记录数, error 回填失败原因
    static QList<Student> query(const QString &noKeyword,
                                const QString &nameKeyword,
                                const QString &grade,       ///< 空 = 不筛选
                                int page, int pageSize,
                                int *total, QString *error);

    /// 年级下拉选项, 如 ["2021级", "2022级", "2023级"]
    static QStringList gradeOptions(QString *error);

    /// 班级下拉选项 (id, 班级名), 供新增/编辑对话框使用
    static QList<QPair<int, QString>> classOptions(QString *error);

    /// 新增学生 (学号唯一索引冲突时返回友好提示)
    static bool add(const Student &s, QString *error);

    /// 按主键更新学生信息
    static bool update(const Student &s, QString *error);

    /// 按主键删除学生 (选课/成绩记录由外键级联删除)
    static bool remove(int id, QString *error);
};
