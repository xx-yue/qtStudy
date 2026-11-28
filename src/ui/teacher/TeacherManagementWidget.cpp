#include "TeacherManagementWidget.h"

#include <QHBoxLayout>            // 各区块水平布局
#include <QHeaderView>            // 表头列宽模式
#include <QLabel>                 // 查询区字段标签
#include <QLineEdit>              // 创建工号/姓名查询框
#include <QMessageBox>            // 查询失败/结果弹窗与删除确认
#include <QPushButton>            // 创建查询/增删改按钮
#include <QStandardItemModel>     // 创建表格数据模型
#include <QTableView>             // 创建表格视图
#include <QVBoxLayout>            // 主垂直布局

#include "services/TeacherService.h"   // 教师查询/增删改业务
#include "ui/common/PaginationBar.h"   // 公共分页组件
#include "ui/teacher/TeacherDialog.h"  // 新增/编辑教师表单

/**
 * @brief 构造教师管理页面: 搭建查询区/操作区/表格/分页栏并完成首次加载
 */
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

/**
 * @brief 按当前查询条件 + 分页条页码查询并填充表格
 */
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

/**
 * @brief 取选中行挂载的数据库 id (未选中返回 0)
 */
int TeacherManagementWidget::selectedTeacherId() const
{
    const QModelIndex index = m_table->currentIndex();
    return index.isValid()
               ? index.siblingAtColumn(0).data(Qt::UserRole).toInt() : 0;
}

/**
 * @brief 选中行变化: 有选中才允许编辑/删除
 */
void TeacherManagementWidget::onSelectionChanged()
{
    const bool has = selectedTeacherId() != 0;
    m_editButton->setEnabled(has);
    m_deleteButton->setEnabled(has);
}

/**
 * @brief 查询按钮/回车: 跳回第 1 页 (分页条发出 pageChanged 刷新)
 */
void TeacherManagementWidget::onSearchClicked() { m_pager->goTo(1); }

/**
 * @brief 重置按钮: 清空查询条件并回第 1 页
 */
void TeacherManagementWidget::onResetClicked()
{
    m_noEdit->clear();
    m_nameEdit->clear();
    m_pager->goTo(1);
}

/**
 * @brief 新增教师: 弹空表单, 保存成功后回第 1 页刷新
 */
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

/**
 * @brief 编辑教师: 从当前行取数据回填表单, 保存成功后刷新
 */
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

/**
 * @brief 删除教师: 二次确认(课程变"未分配")后删除并刷新
 */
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
