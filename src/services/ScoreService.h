#pragma once

#include <QDate>   // updateValue 的考试日期参数
#include <QList>   // 返回的成绩/选项列表容器
#include <QString> // 查询关键字/错误信息等文本类型

#include "models/ScoreRecord.h"  // 本服务操作的成绩实体
#include "models/User.h"         // 按登录角色限定数据范围

/**
 * @brief 成绩业务服务（业务逻辑层, 不含 UI）
 *
 * 按登录角色自动限定数据范围:
 *   admin   -> 全部成绩
 *   teacher -> 仅本人授课课程的成绩 (course.teacher_id = refId)
 *   student -> 仅本人成绩 (student.id = refId)
 */
class ScoreService
{
public:
    /// 录入状态筛选枚举
    enum RecordStatus { All = 0, Pending = 1, Recorded = 2 };

    /// 分页条件查询; total 回填总数
    static QList<ScoreRecord> query(const User &user,
                                    const QString &noKeyword,
                                    const QString &nameKeyword,
                                    int courseId,               ///< 0 = 不筛选
                                    const QString &grade,       ///< 空 = 不筛选
                                    const QString &examType,    ///< 空 = 不筛选
                                    RecordStatus status,
                                    int page, int pageSize,
                                    int *total, QString *error);

    /// 课程下拉选项 (courseId, "C001-C++程序设计"), 已按角色过滤
    static QList<QPair<int, QString>> courseOptions(const User &user, QString *error);

    /// 录入/修改成绩; hasValue=false 表示清空成绩恢复"待录入"
    static bool updateValue(int scoreId, bool hasValue, double value,
                            const QDate &examDate, QString *error);

    /// 某课程的不及格名单 (<60 分, 含期中/期末/补考所有类型)
    static QList<ScoreRecord> failList(int courseId, QString *error);
};
