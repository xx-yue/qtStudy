#pragma once

#include <QList>   // 返回的教师/选项列表容器
#include <QString> // 查询关键字/错误信息等文本类型

#include "models/Teacher.h"  // 本服务操作的教师实体

/**
 * @brief 教师业务服务（业务逻辑层, 不含 UI）
 */
class TeacherService
{
public:
    /// 分页条件查询 (工号/姓名模糊); total 回填总数
    static QList<Teacher> query(const QString &noKeyword,
                                const QString &nameKeyword,
                                int page, int pageSize,
                                int *total, QString *error);

    /// 教师下拉选项 (id, "T001-张伟")
    static QList<QPair<int, QString>> options(QString *error);

    /// 新增教师 (工号唯一索引冲突时返回友好提示)
    static bool add(const Teacher &t, QString *error);

    /// 按主键更新教师信息
    static bool update(const Teacher &t, QString *error);

    /// 按主键删除教师 (其授课课程变"未分配", 课程与成绩不受影响)
    static bool remove(int id, QString *error);
};
