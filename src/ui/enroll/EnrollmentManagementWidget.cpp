#include "EnrollmentManagementWidget.h"

#include <QComboBox>              // 创建课程选择下拉
#include <QHBoxLayout>            // 各区块水平布局
#include <QHeaderView>            // 表头列宽模式
#include <QLabel>                 // 字段标签与已选人数
#include <QMessageBox>            // 查询失败/结果弹窗与退课确认
#include <QPushButton>            // 创建添加/移除按钮
#include <QStandardItemModel>     // 创建表格数据模型
#include <QSqlDatabase>           // 课程下拉直接查询课程表
#include <QSqlQuery>              // 课程下拉查询语句
#include <QTableView>             // 创建选课列表表格
#include <QVBoxLayout>            // 主垂直布局

#include "core/DatabaseManager.h"        // 课程下拉查询用的数据库连接
#include "services/CourseService.h"      // (预留) 课程业务
#include "services/EnrollmentService.h"  // 选课名单查询/选课/退课业务
#include "ui/common/PaginationBar.h"     // 公共分页组件
#include "ui/enroll/EnrollmentDialog.h"  // 添加选课对话框

/**
 * @brief 构造选课管理页面: 加载全部课程下拉, 搭建表格与分页栏
 */
EnrollmentManagementWidget::EnrollmentManagementWidget(QWidget *parent)
    : QWidget(parent)
{
    // ---- 课程选择区 ----
    m_courseCombo = new QComboBox(this);
    m_courseCombo->setMinimumWidth(260);
    QString error;
    // admin 视角: 全部课程
    {
        QSqlQuery q(DatabaseManager::instance().database());
        q.prepare(QStringLiteral(
            "SELECT id, CONCAT(course_no, '-', course_name) FROM course ORDER BY course_no"));
        if (q.exec()) {
            while (q.next())
                m_courseCombo->addItem(q.value(1).toString(), q.value(0).toInt());
        }
    }
    m_courseInfoLabel = new QLabel(this);

    auto *addButton2 = new QPushButton(QStringLiteral("➕ 添加选课"), this);
    m_addButton = addButton2;
    auto *courseLayout = new QHBoxLayout;
    courseLayout->addWidget(new QLabel(QStringLiteral("课程:"), this));
    courseLayout->addWidget(m_courseCombo);
    courseLayout->addWidget(m_courseInfoLabel);
    courseLayout->addStretch();
    courseLayout->addWidget(m_addButton);

    // ---- 表格 ----
    m_model = new QStandardItemModel(0, 4, this);
    m_model->setHorizontalHeaderLabels({QStringLiteral("学号"), QStringLiteral("姓名"),
                                        QStringLiteral("班级"), QStringLiteral("选课日期")});
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);

    // ---- 操作 + 分页 ----
    m_withdrawButton = new QPushButton(QStringLiteral("🗑 移除选课"), this);
    m_withdrawButton->setEnabled(false);
    m_pager = new PaginationBar(this);

    auto *bottomLayout = new QHBoxLayout;
    bottomLayout->addWidget(m_withdrawButton);
    bottomLayout->addStretch();
    bottomLayout->addWidget(m_pager);
    bottomLayout->addStretch();

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(courseLayout);
    mainLayout->addWidget(m_table);
    mainLayout->addLayout(bottomLayout);

    connect(m_courseCombo, &QComboBox::currentIndexChanged,
            this, &EnrollmentManagementWidget::onCourseChanged);
    connect(m_pager, &PaginationBar::pageChanged,
            this, [this] { refresh(); });
    connect(m_addButton, &QPushButton::clicked,
            this, &EnrollmentManagementWidget::onAddClicked);
    connect(m_withdrawButton, &QPushButton::clicked,
            this, &EnrollmentManagementWidget::onWithdrawClicked);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &EnrollmentManagementWidget::onSelectionChanged);

    refresh();
}

/**
 * @brief 按当前课程 + 分页条页码查询选课名单并填充表格
 */
void EnrollmentManagementWidget::refresh()
{
    if (m_courseCombo->count() == 0)
        return;
    const int courseId = m_courseCombo->currentData().toInt();

    QString error;
    m_total = 0;
    const QList<EnrollmentRecord> records = EnrollmentService::enrolledList(
        courseId, m_pager->page(), m_pager->pageSize(), &m_total, &error);
    if (!error.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), error);
        return;
    }

    m_model->removeRows(0, m_model->rowCount());
    for (const EnrollmentRecord &r : records) {
        QList<QStandardItem *> row;
        for (const QString &text : {r.studentNo, r.studentName, r.className,
                                    r.selectDate.toString(QStringLiteral("yyyy-MM-dd"))}) {
            auto *item = new QStandardItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            row << item;
        }
        row.first()->setData(r.id, Qt::UserRole);
        m_model->appendRow(row);
    }

    // 页码越界由 PaginationBar 统一收敛处理
    m_pager->setTotalCount(m_total);
    m_courseInfoLabel->setText(QStringLiteral("已选 %1 人").arg(m_total));
}

/**
 * @brief 取选中行挂载的 student_course.id (未选中返回 0)
 */
int EnrollmentManagementWidget::selectedEnrollmentId() const
{
    const QModelIndex index = m_table->currentIndex();
    return index.isValid()
               ? index.siblingAtColumn(0).data(Qt::UserRole).toInt() : 0;
}

/**
 * @brief 选中行变化: 有选中选课记录才允许移除
 */
void EnrollmentManagementWidget::onSelectionChanged()
{
    m_withdrawButton->setEnabled(selectedEnrollmentId() != 0);
}

/**
 * @brief 切换课程: 回第 1 页 (分页条发出 pageChanged 刷新名单)
 */
void EnrollmentManagementWidget::onCourseChanged()
{
    m_pager->goTo(1);
}

/**
 * @brief 添加选课: 弹出选择学生对话框, 选课后走事务抢课逻辑(受容量约束)
 */
void EnrollmentManagementWidget::onAddClicked()
{
    if (m_courseCombo->count() == 0)
        return;
    const int courseId = m_courseCombo->currentData().toInt();

    EnrollmentDialog dialog(courseId, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString error;
    if (!EnrollmentService::enroll(dialog.selectedStudentId(), courseId, &error)) {
        QMessageBox::critical(this, QStringLiteral("选课失败"), error);
        return;
    }
    QMessageBox::information(this, QStringLiteral("成功"),
                             QStringLiteral("选课成功! 成绩记录已自动生成(待录入)"));
    refresh();
}

/**
 * @brief 移除选课: 二次确认(提示成绩一并删除)后退课并刷新
 */
void EnrollmentManagementWidget::onWithdrawClicked()
{
    const int scId = selectedEnrollmentId();
    if (scId == 0)
        return;
    const int row = m_table->currentIndex().row();
    const QString no = m_model->item(row, 0)->text();
    const QString name = m_model->item(row, 1)->text();

    const auto answer = QMessageBox::question(
        this, QStringLiteral("确认退课"),
        QStringLiteral("确定将学生 %1(%2) 退掉课程 [%3] 吗?\n其该课程的成绩记录将一并删除!")
            .arg(name, no, m_courseCombo->currentText()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QString error;
    if (!EnrollmentService::withdraw(scId, &error)) {
        QMessageBox::critical(this, QStringLiteral("退课失败"), error);
        return;
    }
    refresh();
}
