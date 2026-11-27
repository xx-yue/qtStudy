#pragma once

#include <QList>
#include <QString>

#include "models/Teacher.h"

/**
 * @brief 教师业务服务（业务逻辑层, 不含 UI）
 */
class TeacherService
{
public:
    static QList<Teacher> query(const QString &noKeyword,
                                const QString &nameKeyword,
                                int page, int pageSize,
                                int *total, QString *error);

    /// 教师下拉选项 (id, "T001-张伟")
    static QList<QPair<int, QString>> options(QString *error);

    static bool add(const Teacher &t, QString *error);
    static bool update(const Teacher &t, QString *error);
    static bool remove(int id, QString *error);
};
