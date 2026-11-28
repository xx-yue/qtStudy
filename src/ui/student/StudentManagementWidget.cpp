#include "StudentManagementWidget.h"

#include <QComboBox>              // 年级筛选下拉框
#include <QHBoxLayout>            // 各区块水平布局
#include <QHeaderView>            // 表头列宽模式
#include <QInputDialog>           // 预留的输入对话框(未使用可移除)
#include <QLabel>                 // 查询区字段标签
#include <QLineEdit>              // 创建学号/姓名查询框
#include <QMessageBox>            // 查询失败/增删改结果弹窗
#include <QPushButton>            // 创建查询/增删改按钮
#include <QStandardItemModel>     // 创建表格数据模型
#include <QTableView>             // 创建表格视图
#include <QVBoxLayout>            // 主垂直布局

#include "services/StudentService.h"   // 学生查询/增删改业务
#include "ui/common/PaginationBar.h"   // 公共分页组件
#include "ui/student/StudentDialog.h"  // 新增/编辑学生表单

namespace {
// 表格列标题 (与 refresh() 填充顺序一致)
constexpr const char *kHeaders[] = {
    "学号", "姓名", "性别", "班级", "年级", "电话", "入学日期"
};
}  // namespace

/**
 * @brief 构造学生管理页面: 搭建查询区/操作区/表格/分页栏并完成首次加载
 */
StudentManagementWidget::StudentManagementWidget(QWidget *parent)
    : QWidget(parent)
{
    // ---- 查询条件区 ----
    m_noEdit = new QLineEdit(this);
    m_noEdit->setPlaceholderText(QStringLiteral("按学号查询"));
    m_noEdit->setFixedWidth(160);
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("按姓名查询"));
    m_nameEdit->setFixedWidth(160);
    m_gradeCombo = new QComboBox(this);
    m_gradeCombo->addItem(QStringLiteral("全部年级"));
    QString error;
    for (const QString &g : StudentService::gradeOptions(&error))
        m_gradeCombo->addItem(g);
    m_gradeCombo->setEnabled(m_gradeCombo->count() > 1);

    auto *searchButton = new QPushButton(QStringLiteral("查 询"), this);
    auto *resetButton = new QPushButton(QStringLiteral("重 置"), this);

    auto *filterLayout = new QHBoxLayout;
    filterLayout->addWidget(new QLabel(QStringLiteral("学号:"), this));
    filterLayout->addWidget(m_noEdit);
    filterLayout->addWidget(new QLabel(QStringLiteral("姓名:"), this));
    filterLayout->addWidget(m_nameEdit);
    filterLayout->addWidget(new QLabel(QStringLiteral("年级:"), this));
    filterLayout->addWidget(m_gradeCombo);
    filterLayout->addWidget(searchButton);
    filterLayout->addWidget(resetButton);
    filterLayout->addStretch();

    // ---- 操作按钮区 ----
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
    m_model = new QStandardItemModel(0, 7, this);
    m_model->setHorizontalHeaderLabels({QStringLiteral("学号"), QStringLiteral("姓名"),
                                        QStringLiteral("性别"), QStringLiteral("班级"),
                                        QStringLiteral("年级"), QStringLiteral("电话"),
                                        QStringLiteral("入学日期")});
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setShowGrid(true);

    // ---- 分页栏 (公共组件) ----
    m_pager = new PaginationBar(this);
    auto *pagerLayout = new QHBoxLayout;
    pagerLayout->addWidget(m_pager);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(filterLayout);
    mainLayout->addLayout(actionLayout);
    mainLayout->addWidget(m_table);
    mainLayout->addLayout(pagerLayout);

    // ---- 信号 ----
    connect(searchButton, &QPushButton::clicked,
            this, &StudentManagementWidget::onSearchClicked);
    connect(resetButton, &QPushButton::clicked,
            this, &StudentManagementWidget::onResetClicked);
    connect(m_noEdit, &QLineEdit::returnPressed,
            this, &StudentManagementWidget::onSearchClicked);
    connect(m_nameEdit, &QLineEdit::returnPressed,
            this, &StudentManagementWidget::onSearchClicked);
    connect(m_gradeCombo, &QComboBox::currentIndexChanged,
            this, &StudentManagementWidget::onSearchClicked);
    connect(m_pager, &PaginationBar::pageChanged,
            this, [this] { refresh(); });
    connect(m_addButton, &QPushButton::clicked,
            this, &StudentManagementWidget::onAddClicked);
    connect(m_editButton, &QPushButton::clicked,
            this, &StudentManagementWidget::onEditClicked);
    connect(m_deleteButton, &QPushButton::clicked,
            this, &StudentManagementWidget::onDeleteClicked);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &StudentManagementWidget::onSelectionChanged);

    refresh();
}

/**
 * @brief 按当前查询条件 + 分页条页码查询并填充表格
 */
void StudentManagementWidget::refresh()
{
    QString error;
    m_total = 0;
    const QList<Student> students = StudentService::query(
        m_noEdit->text().trimmed(), m_nameEdit->text().trimmed(),
        m_gradeCombo->currentIndex() <= 0
            ? QString() : m_gradeCombo->currentText(),
        m_pager->page(), m_pager->pageSize(), &m_total, &error);

    if (!error.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), error);
        return;
    }

    // 填充表格
    m_model->removeRows(0, m_model->rowCount());
    for (const Student &s : students) {
        QList<QStandardItem *> row;
        for (const QString &text : {s.studentNo, s.name, s.gender, s.className,
                                    s.grade(), s.phone,
                                    s.enrollmentDate.toString(QStringLiteral("yyyy-MM-dd"))}) {
            auto *item = new QStandardItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            row << item;
        }
        // 学号 item 挂上数据库 id, 后续编辑/删除用
        row.first()->setData(s.id, Qt::UserRole);
        m_model->appendRow(row);
    }

    // 页码越界由 PaginationBar 统一收敛处理
    m_pager->setTotalCount(m_total);
}

/**
 * @brief 取选中行学号 item 挂载的数据库 id (未选中返回 0)
 */
int StudentManagementWidget::selectedStudentId() const
{
    const QModelIndex index = m_table->currentIndex();
    if (!index.isValid())
        return 0;
    const QModelIndex first = index.siblingAtColumn(0);
    return first.data(Qt::UserRole).toInt();
}

/**
 * @brief 选中行变化: 有选中才允许编辑/删除
 */
void StudentManagementWidget::onSelectionChanged()
{
    const bool has = selectedStudentId() != 0;
    m_editButton->setEnabled(has);
    m_deleteButton->setEnabled(has);
}

/**
 * @brief 查询按钮/回车/年级切换: 跳回第 1 页 (分页条发出 pageChanged 刷新)
 */
void StudentManagementWidget::onSearchClicked()
{
    m_pager->goTo(1);   // 总是发出 pageChanged, 已在第 1 页时也会刷新
}

/**
 * @brief 重置按钮: 清空全部查询条件并回第 1 页
 */
void StudentManagementWidget::onResetClicked()
{
    m_noEdit->clear();
    m_nameEdit->clear();
    m_gradeCombo->setCurrentIndex(0);
    m_pager->goTo(1);
}

/**
 * @brief 新增学生: 弹空表单, 保存成功后回第 1 页刷新
 */
void StudentManagementWidget::onAddClicked()
{
    StudentDialog dialog(Student(), this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString error;
    if (!StudentService::add(dialog.student(), &error)) {
        QMessageBox::critical(this, QStringLiteral("新增失败"), error);
        return;
    }
    QMessageBox::information(this, QStringLiteral("成功"),
                             QStringLiteral("学生 %1 添加成功")
                                 .arg(dialog.student().name));
    m_pager->goTo(1);
}

/**
 * @brief 编辑学生: 从当前行取数据回填表单, 保存成功后刷新
 */
void StudentManagementWidget::onEditClicked()
{
    // 从表格当前行取回完整数据
    const QModelIndex index = m_table->currentIndex();
    if (!index.isValid())
        return;
    const int row = index.row();
    Student s;
    s.id        = m_model->item(row, 0)->data(Qt::UserRole).toInt();
    s.studentNo = m_model->item(row, 0)->text();
    s.name      = m_model->item(row, 1)->text();
    s.gender    = m_model->item(row, 2)->text();
    s.className = m_model->item(row, 3)->text();
    s.phone     = m_model->item(row, 5)->text();
    s.enrollmentDate = QDate::fromString(m_model->item(row, 6)->text(),
                                         QStringLiteral("yyyy-MM-dd"));
    // classId 通过班级名匹配 (classOptions)
    QString error;
    for (const auto &opt : StudentService::classOptions(&error)) {
        if (opt.second == s.className) { s.classId = opt.first; break; }
    }

    StudentDialog dialog(s, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    if (!StudentService::update(dialog.student(), &error)) {
        QMessageBox::critical(this, QStringLiteral("编辑失败"), error);
        return;
    }
    refresh();
}

/**
 * @brief 删除学生: 二次确认(提示级联删除)后删除并刷新
 */
void StudentManagementWidget::onDeleteClicked()
{
    const int id = selectedStudentId();
    if (id == 0)
        return;
    const int row = m_table->currentIndex().row();
    const QString no = m_model->item(row, 0)->text();
    const QString name = m_model->item(row, 1)->text();

    const auto answer = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定删除学生 %1(%2) 吗?\n该学生的选课和成绩记录也会一并删除!")
            .arg(name, no),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QString error;
    if (!StudentService::remove(id, &error)) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), error);
        return;
    }
    refresh();
}
