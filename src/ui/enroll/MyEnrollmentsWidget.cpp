#include "MyEnrollmentsWidget.h"

#include <QBrush>                 // 成绩列着色
#include <QColor>                 // 着色用的颜色值
#include <QHBoxLayout>            // (未使用的水平布局预留)
#include <QHeaderView>            // 表头列宽模式
#include <QLabel>                 // 概要信息标签
#include <QMessageBox>            // 查询失败弹窗
#include <QStandardItemModel>     // 创建表格数据模型
#include <QTableView>             // 创建表格视图
#include <QVBoxLayout>            // 主垂直布局

#include "services/EnrollmentService.h"   // 我的选课查询
#include "ui/common/PaginationBar.h"      // 公共分页组件

/**
 * @brief 构造我的选课页面: 概要标签+课程表格+分页栏, 完成首次加载
 */
MyEnrollmentsWidget::MyEnrollmentsWidget(const User &user, QWidget *parent)
    : QWidget(parent)
    , m_user(user)
{
    // ---- 概要信息 ----
    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setStyleSheet(QStringLiteral(
        "font-size: 14px; color: #2c5aa0; padding: 4px;"));

    // ---- 表格 ----
    m_model = new QStandardItemModel(0, 8, this);
    m_model->setHorizontalHeaderLabels({
        QStringLiteral("课程编号"), QStringLiteral("课程名称"), QStringLiteral("授课教师"),
        QStringLiteral("学分"), QStringLiteral("学时"), QStringLiteral("开课学期"),
        QStringLiteral("选课日期"), QStringLiteral("期末成绩")});
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);

    // ---- 分页栏 ----
    m_pager = new PaginationBar(this);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(m_summaryLabel);
    mainLayout->addWidget(m_table);
    mainLayout->addWidget(m_pager);

    connect(m_pager, &PaginationBar::pageChanged, this, [this] { refresh(); });

    refresh();
}

/**
 * @brief 查询本人选课课程并填充表格 (待录入灰色/不及格红色), 汇总学分与成绩
 */
void MyEnrollmentsWidget::refresh()
{
    QString error;
    m_total = 0;
    // user.refId 即学生表 id (登录时由 sys_user 带出)
    const QList<MyCourseRecord> records = EnrollmentService::myCourses(
        m_user.refId, m_pager->page(), m_pager->pageSize(), &m_total, &error);
    if (!error.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), error);
        return;
    }

    m_model->removeRows(0, m_model->rowCount());
    double totalCredit = 0;
    int recordedCount = 0;
    for (const MyCourseRecord &r : records) {
        const QString scoreText = r.hasScore
                                      ? QString::number(r.score, 'f', 1)
                                      : QStringLiteral("待录入");
        QList<QStandardItem *> row;
        for (const QString &text : {r.courseNo, r.courseName, r.teacherName,
                                    QString::number(r.credit, 'f', 1),
                                    QString::number(r.hours),
                                    r.semester.isEmpty()
                                        ? QStringLiteral("--") : r.semester,
                                    r.selectDate.toString(QStringLiteral("yyyy-MM-dd")),
                                    scoreText}) {
            auto *item = new QStandardItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            row << item;
        }
        // 成绩列: 待录入灰色提示, 不及格红色
        if (!r.hasScore)
            row[7]->setForeground(QBrush(QColor(0x88, 0x88, 0x88)));
        else {
            ++recordedCount;
            if (r.score < 60)
                row[7]->setForeground(QBrush(QColor(0xd0, 0x3a, 0x3a)));
        }
        totalCredit += r.credit;
        m_model->appendRow(row);
    }

    m_pager->setTotalCount(m_total);
    m_summaryLabel->setText(QStringLiteral(
        "%1 同学, 您共选修 %2 门课程 (共 %3 学分), %4 门已出成绩")
        .arg(m_user.realName).arg(m_total)
        .arg(totalCredit, 0, 'f', 1).arg(recordedCount));
}
