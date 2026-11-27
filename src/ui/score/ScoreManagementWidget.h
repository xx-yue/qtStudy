#pragma once

#include <QWidget>

#include "models/ScoreRecord.h"
#include "models/User.h"
#include "services/ScoreService.h"

class QComboBox;
class QLineEdit;
class QPushButton;
class QStandardItemModel;
class QTableView;
class PaginationBar;

/**
 * @brief 成绩管理页面（界面层, 按角色复用）
 *
 *   admin   : 全库成绩查询 + 录入/修改
 *   teacher : 本人授课课程的成绩录入/修改
 *   student : 本人成绩只读查看
 */
class ScoreManagementWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ScoreManagementWidget(const User &user, QWidget *parent = nullptr);

private slots:
    void onSearchClicked();
    void onResetClicked();
    void onEditClicked();
    void onSelectionChanged();

private:
    void refresh();
    int  selectedScoreId() const;

    User m_user;
    bool m_canEdit = false;             ///< student 只读

    // 查询条件
    QLineEdit *m_noEdit;
    QLineEdit *m_nameEdit;
    QComboBox *m_courseCombo;           ///< userData = courseId, 0=全部
    QComboBox *m_gradeCombo;
    QComboBox *m_examCombo;
    QComboBox *m_statusCombo;

    // 表格
    QTableView *m_table;
    QStandardItemModel *m_model;

    // 公共分页组件 (页码/每页条数的唯一数据源)
    PaginationBar *m_pager;

    // 操作按钮
    QPushButton *m_editButton;

    int m_total = 0;
};
