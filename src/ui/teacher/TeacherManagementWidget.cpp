#include "TeacherManagementWidget.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardItemModel>
#include <QTableView>
#include <QVBoxLayout>

#include "services/TeacherService.h"
#include "ui/common/PaginationBar.h"
#include "ui/teacher/TeacherDialog.h"

TeacherManagementWidget::TeacherManagementWidget(QWidget *parent)
    : QWidget(parent)
{
    // ---- 查询区 ----
    m_noEdit = new QLineEdit(this);
    m_noEdit->setPlaceholderText(QStringLiteral("按工号查询"));
    m_noEdit->setFixedWidth(160);
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("按姓名查询"));
    m_nameEdit->setFixedWidth(160);
    auto *searchButton = new QPushButton(QStringLiteral("查 询"), this);
    auto *resetButton = new QPushButton(QStringLiteral("重 置"), this);

    auto *filterLayout = new QHBoxLayout;
    filterLayout->addWidget(new QLabel(QStringLiteral("工号:"), this));
    filterLayout->addWidget(m_noEdit);
    filterLayout->addWidget(new QLabel(QStringLiteral("姓名:"), this));
    filterLayout->addWidget(m_nameEdit);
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
    m_model = new QStandardItemModel(0, 5, this);
    m_model->setHorizontalHeaderLabels({QStringLiteral("工号"), QStringLiteral("姓名"),
                                        QStringLiteral("性别"), QStringLiteral("职称"),
                                        QStringLiteral("电话")});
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
            this, &TeacherManagementWidget::onSearchClicked);
    connect(resetButton, &QPushButton::clicked,
            this, &TeacherManagementWidget::onResetClicked);
    connect(m_noEdit, &QLineEdit::returnPressed,
            this, &TeacherManagementWidget::onSearchClicked);
    connect(m_nameEdit, &QLineEdit::returnPressed,
            this, &TeacherManagementWidget::onSearchClicked);
    connect(m_pager, &PaginationBar::pageChanged,
            this, [this] { refresh(); });
    connect(m_addButton, &QPushButton::clicked,
            this, &TeacherManagementWidget::onAddClicked);
    connect(m_editButton, &QPushButton::clicked,
            this, &TeacherManagementWidget::onEditClicked);
    connect(m_deleteButton, &QPushButton::clicked,
            this, &TeacherManagementWidget::onDeleteClicked);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &TeacherManagementWidget::onSelectionChanged);

    refresh();
}

void TeacherManagementWidget::refresh()
{
    QString error;
    m_total = 0;
    const QList<Teacher> teachers = TeacherService::query(
        m_noEdit->text().trimmed(), m_nameEdit->text().trimmed(),
        m_pager->page(), m_pager->pageSize(), &m_total, &error);
    if (!error.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), error);
        return;
    }

    m_model->removeRows(0, m_model->rowCount());
    for (const Teacher &t : teachers) {
        QList<QStandardItem *> row;
        for (const QString &text : {t.teacherNo, t.name, t.gender, t.title, t.phone}) {
            auto *item = new QStandardItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            row << item;
        }
        row.first()->setData(t.id, Qt::UserRole);
        m_model->appendRow(row);
    }

    // 页码越界由 PaginationBar 统一收敛处理
    m_pager->setTotalCount(m_total);
}

int TeacherManagementWidget::selectedTeacherId() const
{
    const QModelIndex index = m_table->currentIndex();
    return index.isValid()
               ? index.siblingAtColumn(0).data(Qt::UserRole).toInt() : 0;
}

void TeacherManagementWidget::onSelectionChanged()
{
    const bool has = selectedTeacherId() != 0;
    m_editButton->setEnabled(has);
    m_deleteButton->setEnabled(has);
}

void TeacherManagementWidget::onSearchClicked() { m_pager->goTo(1); }

void TeacherManagementWidget::onResetClicked()
{
    m_noEdit->clear();
    m_nameEdit->clear();
    m_pager->goTo(1);
}

void TeacherManagementWidget::onAddClicked()
{
    TeacherDialog dialog(Teacher(), this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    QString error;
    if (!TeacherService::add(dialog.teacher(), &error)) {
        QMessageBox::critical(this, QStringLiteral("新增失败"), error);
        return;
    }
    m_pager->goTo(1);
}

void TeacherManagementWidget::onEditClicked()
{
    const int row = m_table->currentIndex().row();
    if (row < 0)
        return;
    Teacher t;
    t.id        = m_model->item(row, 0)->data(Qt::UserRole).toInt();
    t.teacherNo = m_model->item(row, 0)->text();
    t.name      = m_model->item(row, 1)->text();
    t.gender    = m_model->item(row, 2)->text();
    t.title     = m_model->item(row, 3)->text();
    t.phone     = m_model->item(row, 4)->text();

    TeacherDialog dialog(t, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    QString error;
    if (!TeacherService::update(dialog.teacher(), &error)) {
        QMessageBox::critical(this, QStringLiteral("编辑失败"), error);
        return;
    }
    refresh();
}

void TeacherManagementWidget::onDeleteClicked()
{
    const int id = selectedTeacherId();
    if (id == 0)
        return;
    const int row = m_table->currentIndex().row();
    const QString no = m_model->item(row, 0)->text();
    const QString name = m_model->item(row, 1)->text();

    const auto answer = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定删除教师 %1(%2) 吗?\n其授课课程将变为\"未分配教师\", 不会删除课程与成绩!")
            .arg(name, no),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QString error;
    if (!TeacherService::remove(id, &error)) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), error);
        return;
    }
    refresh();
}
