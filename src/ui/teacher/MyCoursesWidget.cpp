#include "MyCoursesWidget.h"

#include <QBrush>                 // 统计列着色
#include <QColor>                 // 着色用的颜色值
#include <QHBoxLayout>            // 操作区水平布局
#include <QHeaderView>            // 表头列宽模式
#include <QLabel>                 // 概要信息标签
#include <QMessageBox>            // 创建课程结果弹窗
#include <QPushButton>            // 创建新建课程/名单按钮
#include <QStandardItemModel>     // 创建表格数据模型
#include <QTableView>             // 创建表格视图
#include <QVBoxLayout>            // 主垂直布局

#include "services/CourseService.h"   // 我的课程+统计查询, 新建课程
#include "ui/common/PaginationBar.h"  // 公共分页组件
#include "ui/course/CourseDialog.h"   // 新建课程表单(锁定授课教师)
#include "ui/teacher/CourseDetailDialog.h"  // 选课/不及格名单对话框

/**
 * @brief 构造我的课程页面: 概要标签+新建课程按钮+统计表格+分页栏
 */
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
    // 新建课程: 教师端锁定授课教师为自己, 创建成功后刷新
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

/**
 * @brief 查询本人课程+成绩统计并填充表格 (平均分<70橙色, 不及格>0红色)
 */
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

/**
 * @brief 取选中行挂载的课程 id (未选中返回 0)
 */
int MyCoursesWidget::selectedCourseId() const
{
    const QModelIndex index = m_table->currentIndex();
    return index.isValid()
               ? index.siblingAtColumn(0).data(Qt::UserRole).toInt() : 0;
}

/**
 * @brief 选中行变化: 有选中课程才允许查看名单
 */
void MyCoursesWidget::onSelectionChanged()
{
    const bool has = selectedCourseId() != 0;
    m_enrolledButton->setEnabled(has);
    m_failButton->setEnabled(has);
}

/**
 * @brief 查看选中课程的选课人员名单 (弹出名单对话框)
 */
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

/**
 * @brief 查看选中课程的不及格名单 (弹出名单对话框)
 */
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
