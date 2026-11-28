#include "MyCoursesWidget.h"

#include <QBrush>
#include <QColor>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardItemModel>
#include <QTableView>
#include <QVBoxLayout>

#include "services/CourseService.h"
#include "ui/common/PaginationBar.h"
#include "ui/course/CourseDialog.h"
#include "ui/teacher/CourseDetailDialog.h"

MyCoursesWidget::MyCoursesWidget(const User &user, QWidget *parent)
    : QWidget(parent)
    , m_user(user)
{
    // ---- 概要信息 ----
    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setStyleSheet(QStringLiteral(
        "font-size: 14px; color: #2c5aa0; padding: 4px;"));

    // ---- 操作区 ----
    QPushButton *addCourseButton = new QPushButton(QStringLiteral("➕ 新建课程"), this);
    m_enrolledButton = new QPushButton(QStringLiteral("📋 选课名单"), this);
    m_failButton = new QPushButton(QStringLiteral("⚠ 不及格名单"), this);
    m_enrolledButton->setEnabled(false);
    m_failButton->setEnabled(false);
    auto *actionLayout = new QHBoxLayout;
    actionLayout->addWidget(addCourseButton);
    actionLayout->addWidget(m_enrolledButton);
    actionLayout->addWidget(m_failButton);
    actionLayout->addStretch();

    // ---- 表格 ----
    m_model = new QStandardItemModel(0, 9, this);
    m_model->setHorizontalHeaderLabels({
        QStringLiteral("课程编号"), QStringLiteral("课程名称"), QStringLiteral("学分"),
        QStringLiteral("学时"), QStringLiteral("开课学期"), QStringLiteral("选课人数"),
        QStringLiteral("容量"), QStringLiteral("平均分"), QStringLiteral("不及格人数")});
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
    mainLayout->addLayout(actionLayout);
    mainLayout->addWidget(m_table);
    mainLayout->addWidget(m_pager);

    connect(m_pager, &PaginationBar::pageChanged, this, [this] { refresh(); });
    connect(addCourseButton, &QPushButton::clicked, this, [this] {
        Course c;
        c.teacherId = m_user.refId;               // 新课程挂到自己名下
        CourseDialog dialog(c, m_user.refId, this);
        if (dialog.exec() != QDialog::Accepted)
            return;
        QString err;
        if (!CourseService::add(dialog.course(), &err)) {
            QMessageBox::critical(this, QStringLiteral("创建失败"), err);
            return;
        }
        QMessageBox::information(this, QStringLiteral("成功"),
                                 QStringLiteral("课程 %1 创建成功, 学生可在选课中心抢课!")
                                     .arg(dialog.course().courseName));
        refresh();
    });
    connect(m_enrolledButton, &QPushButton::clicked,
            this, &MyCoursesWidget::onViewEnrolledClicked);
    connect(m_failButton, &QPushButton::clicked,
            this, &MyCoursesWidget::onViewFailClicked);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MyCoursesWidget::onSelectionChanged);

    refresh();
}

void MyCoursesWidget::refresh()
{
    QString error;
    m_total = 0;
    // user.refId 即教师表 id (登录时由 sys_user 带出)
    const QList<CourseStat> stats = CourseService::queryByTeacherWithStats(
        m_user.refId, m_pager->page(), m_pager->pageSize(), &m_total, &error);
    if (!error.isEmpty()) {
        m_summaryLabel->setText(QStringLiteral("查询失败: ") + error);
        return;
    }

    m_model->removeRows(0, m_model->rowCount());
    for (const CourseStat &stat : stats) {
        QList<QStandardItem *> row;
        const QString avgText = stat.avgScore >= 0
                                    ? QString::number(stat.avgScore, 'f', 1)
                                    : QStringLiteral("--");
        for (const QString &text : {stat.course.courseNo, stat.course.courseName,
                                    QString::number(stat.course.credit, 'f', 1),
                                    QString::number(stat.course.hours),
                                    stat.course.semester.isEmpty()
                                        ? QStringLiteral("--") : stat.course.semester,
                                    QString::number(stat.course.enrolledCount),
                                    QString::number(stat.course.capacity),
                                    avgText,
                                    QString::number(stat.failCount)}) {
            auto *item = new QStandardItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            row << item;
        }
        // 平均分列标色: <70 橙色提示
        if (stat.avgScore >= 0 && stat.avgScore < 70)
            row[7]->setForeground(QBrush(QColor(0xe0, 0x7b, 0x00)));
        // 不及格人数 > 0 标红
        if (stat.failCount > 0)
            row[8]->setForeground(QBrush(QColor(0xd0, 0x3a, 0x3a)));
        row.first()->setData(stat.course.id, Qt::UserRole);
        m_model->appendRow(row);
    }

    m_pager->setTotalCount(m_total);
    m_summaryLabel->setText(QStringLiteral(
        "%1 老师, 您本学期共授课 %2 门").arg(m_user.realName).arg(m_total));
}

int MyCoursesWidget::selectedCourseId() const
{
    const QModelIndex index = m_table->currentIndex();
    return index.isValid()
               ? index.siblingAtColumn(0).data(Qt::UserRole).toInt() : 0;
}

void MyCoursesWidget::onSelectionChanged()
{
    const bool has = selectedCourseId() != 0;
    m_enrolledButton->setEnabled(has);
    m_failButton->setEnabled(has);
}

void MyCoursesWidget::onViewEnrolledClicked()
{
    const int row = m_table->currentIndex().row();
    if (row < 0)
        return;
    Course c;
    c.id         = m_model->item(row, 0)->data(Qt::UserRole).toInt();
    c.courseNo   = m_model->item(row, 0)->text();
    c.courseName = m_model->item(row, 1)->text();

    CourseDetailDialog dialog(c, CourseDetailDialog::EnrolledList, this);
    dialog.exec();
}

void MyCoursesWidget::onViewFailClicked()
{
    const int row = m_table->currentIndex().row();
    if (row < 0)
        return;
    Course c;
    c.id         = m_model->item(row, 0)->data(Qt::UserRole).toInt();
    c.courseNo   = m_model->item(row, 0)->text();
    c.courseName = m_model->item(row, 1)->text();

    CourseDetailDialog dialog(c, CourseDetailDialog::FailList, this);
    dialog.exec();
}
