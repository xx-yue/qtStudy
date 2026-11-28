#include "CourseManagementWidget.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardItemModel>
#include <QTableView>
#include <QVBoxLayout>

#include "services/CourseService.h"
#include "services/TeacherService.h"
#include "ui/common/PaginationBar.h"
#include "ui/course/CourseDialog.h"

CourseManagementWidget::CourseManagementWidget(QWidget *parent)
    : QWidget(parent)
{
    // ---- 查询区 ----
    m_keywordEdit = new QLineEdit(this);
    m_keywordEdit->setPlaceholderText(QStringLiteral("按课程编号或名称查询"));
    m_keywordEdit->setFixedWidth(240);
    auto *searchButton = new QPushButton(QStringLiteral("查 询"), this);
    auto *resetButton = new QPushButton(QStringLiteral("重 置"), this);

    auto *filterLayout = new QHBoxLayout;
    filterLayout->addWidget(new QLabel(QStringLiteral("关键字:"), this));
    filterLayout->addWidget(m_keywordEdit);
    filterLayout->addWidget(searchButton);
    filterLayout->addWidget(resetButton);
    filterLayout->addStretch();

    // ---- 操作区 ----
    m_addButton = new QPushButton(QStringLiteral("➕ 新增"), this);
    m_editButton = new QPushButton(QStringLiteral("✏ 编辑"), this);
    m_deleteButton = new QPushButton(QStringLiteral("🗑 删除"), this);
    m_editButton->setEnabled(false);
    m_deleteButton->setEnabled(false);
    auto *actionLayout = new QHBoxLayout;
    actionLayout->addWidget(m_addButton);
    actionLayout->addWidget(m_editButton);
    actionLayout->addWidget(m_deleteButton);
    actionLayout->addStretch();

    // ---- 表格 ----
    m_model = new QStandardItemModel(0, 8, this);
    m_model->setHorizontalHeaderLabels({
        QStringLiteral("编号"), QStringLiteral("课程名称"), QStringLiteral("学分"),
        QStringLiteral("学时"), QStringLiteral("授课教师"), QStringLiteral("学期"),
        QStringLiteral("容量"), QStringLiteral("选课人数")});
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);

    // ---- 分页栏 (公共组件) ----
    m_pager = new PaginationBar(this);
    auto *pagerLayout = new QHBoxLayout;
    pagerLayout->addWidget(m_pager);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(filterLayout);
    mainLayout->addLayout(actionLayout);
    mainLayout->addWidget(m_table);
    mainLayout->addLayout(pagerLayout);

    connect(searchButton, &QPushButton::clicked,
            this, &CourseManagementWidget::onSearchClicked);
    connect(resetButton, &QPushButton::clicked,
            this, &CourseManagementWidget::onResetClicked);
    connect(m_keywordEdit, &QLineEdit::returnPressed,
            this, &CourseManagementWidget::onSearchClicked);
    connect(m_pager, &PaginationBar::pageChanged,
            this, [this] { refresh(); });
    connect(m_addButton, &QPushButton::clicked,
            this, &CourseManagementWidget::onAddClicked);
    connect(m_editButton, &QPushButton::clicked,
            this, &CourseManagementWidget::onEditClicked);
    connect(m_deleteButton, &QPushButton::clicked,
            this, &CourseManagementWidget::onDeleteClicked);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &CourseManagementWidget::onSelectionChanged);

    refresh();
}

void CourseManagementWidget::refresh()
{
    QString error;
    m_total = 0;
    const QList<Course> courses = CourseService::query(
        m_keywordEdit->text().trimmed(), m_pager->page(), m_pager->pageSize(),
        &m_total, &error);
    if (!error.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), error);
        return;
    }

    m_model->removeRows(0, m_model->rowCount());
    for (const Course &c : courses) {
        QList<QStandardItem *> row;
        for (const QString &text : {c.courseNo, c.courseName,
                                    QString::number(c.credit, 'f', 1),
                                    QString::number(c.hours), c.teacherName,
                                    c.semester, QString::number(c.capacity),
                                    QString::number(c.enrolledCount)}) {
            auto *item = new QStandardItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            row << item;
        }
        row.first()->setData(c.id, Qt::UserRole);
        m_model->appendRow(row);
    }

    // 页码越界由 PaginationBar 统一收敛处理
    m_pager->setTotalCount(m_total);
}

int CourseManagementWidget::selectedCourseId() const
{
    const QModelIndex index = m_table->currentIndex();
    return index.isValid()
               ? index.siblingAtColumn(0).data(Qt::UserRole).toInt() : 0;
}

void CourseManagementWidget::onSelectionChanged()
{
    const bool has = selectedCourseId() != 0;
    m_editButton->setEnabled(has);
    m_deleteButton->setEnabled(has);
}

void CourseManagementWidget::onSearchClicked() { m_pager->goTo(1); }

void CourseManagementWidget::onResetClicked()
{
    m_keywordEdit->clear();
    m_pager->goTo(1);
}

void CourseManagementWidget::onAddClicked()
{
    CourseDialog dialog(Course(), 0, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    QString error;
    if (!CourseService::add(dialog.course(), &error)) {
        QMessageBox::critical(this, QStringLiteral("新增失败"), error);
        return;
    }
    m_pager->goTo(1);
}

void CourseManagementWidget::onEditClicked()
{
    const int row = m_table->currentIndex().row();
    if (row < 0)
        return;
    Course c;
    c.id          = m_model->item(row, 0)->data(Qt::UserRole).toInt();
    c.courseNo    = m_model->item(row, 0)->text();
    c.courseName  = m_model->item(row, 1)->text();
    c.credit      = m_model->item(row, 2)->text().toDouble();
    c.hours       = m_model->item(row, 3)->text().toInt();
    c.teacherName = m_model->item(row, 4)->text();
    c.semester    = m_model->item(row, 5)->text();
    c.capacity    = m_model->item(row, 6)->text().toInt();
    c.enrolledCount = m_model->item(row, 7)->text().toInt();
    // teacherId 通过教师名匹配回填
    QString error;
    for (const auto &opt : TeacherService::options(&error)) {
        if (opt.second == c.teacherName) { c.teacherId = opt.first; break; }
    }

    CourseDialog dialog(c, 0, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    if (!CourseService::update(dialog.course(), &error)) {
        QMessageBox::critical(this, QStringLiteral("编辑失败"), error);
        return;
    }
    refresh();
}

void CourseManagementWidget::onDeleteClicked()
{
    const int id = selectedCourseId();
    if (id == 0)
        return;
    const int row = m_table->currentIndex().row();
    const QString no = m_model->item(row, 0)->text();
    const QString name = m_model->item(row, 1)->text();
    const int enrolled = m_model->item(row, 7)->text().toInt();

    const auto answer = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定删除课程 %1(%2) 吗?\n该课程 %3 条选课及对应成绩记录将一并删除!")
            .arg(name, no).arg(enrolled),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QString error;
    if (!CourseService::remove(id, &error)) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), error);
        return;
    }
    refresh();
}
