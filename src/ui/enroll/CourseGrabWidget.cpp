#include "CourseGrabWidget.h"

#include <QBrush>                 // 状态列着色
#include <QColor>                 // 着色用的颜色值
#include <QHBoxLayout>            // 操作区水平布局
#include <QHeaderView>            // 表头列宽模式
#include <QLabel>                 // 概要信息标签
#include <QMessageBox>            // 抢课成功/失败弹窗
#include <QPushButton>            // 创建抢课按钮
#include <QStandardItemModel>     // 创建表格数据模型
#include <QTableView>             // 创建课程列表表格
#include <QVBoxLayout>            // 主垂直布局

#include "services/EnrollmentService.h"   // 课程列表查询与事务抢课
#include "ui/common/PaginationBar.h"      // 公共分页组件

/**
 * @brief 构造选课中心页面: 概要标签+课程列表+抢课按钮+分页栏
 */
CourseGrabWidget::CourseGrabWidget(const User &user, QWidget *parent)
    : QWidget(parent)
    , m_user(user)
{
    // ---- 概要信息 ----
    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setStyleSheet(QStringLiteral(
        "font-size: 14px; color: #2c5aa0; padding: 4px;"));

    // ---- 操作区 ----
    m_grabButton = new QPushButton(QStringLiteral("🎯 抢这门课!"), this);
    m_grabButton->setEnabled(false);
    m_grabButton->setStyleSheet(QStringLiteral(
        "QPushButton { padding: 6px 18px; }"));
    auto *actionLayout = new QHBoxLayout;
    actionLayout->addWidget(m_grabButton);
    actionLayout->addStretch();

    // ---- 表格 ----
    m_model = new QStandardItemModel(0, 8, this);
    m_model->setHorizontalHeaderLabels({
        QStringLiteral("课程编号"), QStringLiteral("课程名称"), QStringLiteral("授课教师"),
        QStringLiteral("学分"), QStringLiteral("学时"), QStringLiteral("容量"),
        QStringLiteral("已选人数"), QStringLiteral("状态")});
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);

    // ---- 分页栏 ----
    m_pager = new PaginationBar(this);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(m_summaryLabel);
    mainLayout->addLayout(actionLayout);
    mainLayout->addWidget(m_table);
    mainLayout->addWidget(m_pager);

    connect(m_pager, &PaginationBar::pageChanged, this, [this] { refresh(); });
    connect(m_grabButton, &QPushButton::clicked,
            this, &CourseGrabWidget::onGrabClicked);
    connect(m_table, &QTableView::doubleClicked,
            this, &CourseGrabWidget::onGrabClicked);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &CourseGrabWidget::onSelectionChanged);

    refresh();
}

/**
 * @brief 查询全部课程并填充表格 (状态列着色: 已选修绿/已满红), 统计可抢数
 */
void CourseGrabWidget::refresh()
{
    QString error;
    m_total = 0;
    const QList<GrabCourseRecord> records = EnrollmentService::availableCourses(
        m_user.refId, m_pager->page(), m_pager->pageSize(), &m_total, &error);
    if (!error.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), error);
        return;
    }

    m_model->removeRows(0, m_model->rowCount());
    int available = 0;
    for (const GrabCourseRecord &r : records) {
        QList<QStandardItem *> row;
        for (const QString &text : {r.courseNo, r.courseName, r.teacherName,
                                    QString::number(r.credit, 'f', 1),
                                    QString::number(r.hours),
                                    QString::number(r.capacity),
                                    QString::number(r.enrolledCount),
                                    r.stateText()}) {
            auto *item = new QStandardItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            row << item;
        }
        // 状态列着色
        if (r.selected)
            row[7]->setForeground(QBrush(QColor(0x2e, 0x8b, 0x57)));   // 已选修-绿
        else if (r.full())
            row[7]->setForeground(QBrush(QColor(0xd0, 0x3a, 0x3a)));   // 已满-红
        else
            ++available;
        row.first()->setData(r.courseId, Qt::UserRole);
        // 记录状态, 供抢课按钮判断
        row.first()->setData(r.selected ? 2 : (r.full() ? 1 : 0),
                             Qt::UserRole + 1);
        m_model->appendRow(row);
    }

    m_pager->setTotalCount(m_total);
    m_summaryLabel->setText(QStringLiteral(
        "%1 同学, 共 %2 门课程开放选课, 其中 %3 门可以抢!")
        .arg(m_user.realName).arg(m_total).arg(available));
}

/**
 * @brief 取选中行的状态 (0可抢 1已满 2已选修, 未选中 -1)
 */
int CourseGrabWidget::selectedRowState() const
{
    const QModelIndex index = m_table->currentIndex();
    if (!index.isValid())
        return -1;
    return m_model->item(index.row(), 0)->data(Qt::UserRole + 1).toInt();
}

/**
 * @brief 抢课: 调用事务抢课逻辑, 成功提示, 失败弹原因并刷新人数状态
 */
void CourseGrabWidget::onGrabClicked()
{
    const QModelIndex index = m_table->currentIndex();
    if (!index.isValid())
        return;
    const int row = index.row();
    const int courseId = m_model->item(row, 0)->data(Qt::UserRole).toInt();
    const int state = m_model->item(row, 0)->data(Qt::UserRole + 1).toInt();
    const QString courseName = m_model->item(row, 1)->text();

    if (state == 2) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("您已选修「%1」, 无需重复抢课")
                                     .arg(courseName));
        return;
    }

    QString error;
    if (!EnrollmentService::grabCourse(m_user.refId, courseId, &error)) {
        QMessageBox::warning(this, QStringLiteral("抢课失败"), error);
        refresh();   // 人数/状态可能已变化, 刷新
        return;
    }
    QMessageBox::information(this, QStringLiteral("🎉 抢课成功"),
                             QStringLiteral("恭喜! 您已成功选修「%1」\n"
                                            "成绩记录已自动生成, 可在\"我的成绩\"查看")
                                 .arg(courseName));
    refresh();
}

/**
 * @brief 选中行变化: 只有"可抢"状态的课程才能点抢课按钮
 */
void CourseGrabWidget::onSelectionChanged()
{
    const int state = selectedRowState();
    // 只有"可抢"状态的课程才能点抢课按钮
    m_grabButton->setEnabled(state == 0);
}
