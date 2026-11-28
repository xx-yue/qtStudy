#include "ScoreManagementWidget.h"

#include <QBrush>                 // "待录入"文字红色前景
#include <QComboBox>              // 创建课程/年级/考试/状态下拉框
#include <QColor>                 // 着色用的颜色值
#include <QHBoxLayout>            // 各区块水平布局
#include <QHeaderView>            // 表头列宽模式
#include <QLabel>                 // 查询区字段标签
#include <QLineEdit>              // 创建学号/姓名查询框
#include <QMessageBox>            // 查询/保存失败弹窗
#include <QPushButton>            // 创建查询/录入按钮
#include <QStandardItemModel>     // 创建表格数据模型
#include <QTableView>             // 创建表格视图
#include <QVBoxLayout>            // 主垂直布局

#include "services/ScoreService.h"    // 成绩查询/录入业务
#include "services/StudentService.h"  // 年级下拉选项
#include "ui/common/PaginationBar.h"  // 公共分页组件
#include "ui/score/ScoreEditDialog.h" // 录入成绩对话框

/**
 * @brief 构造成绩页面: 按角色搭建查询区/表格, 加载课程与年级选项并首次加载
 */
ScoreManagementWidget::ScoreManagementWidget(const User &user, QWidget *parent)
    : QWidget(parent)
    , m_user(user)
    , m_canEdit(!user.isStudent())      // 学生只读
{
    // ---- 查询条件区 ----
    m_noEdit = new QLineEdit(this);
    m_noEdit->setPlaceholderText(QStringLiteral("按学号查询"));
    m_noEdit->setFixedWidth(150);
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("按姓名查询"));
    m_nameEdit->setFixedWidth(150);

    m_courseCombo = new QComboBox(this);
    m_courseCombo->addItem(QStringLiteral("全部课程"), 0);   // userData = courseId
    QString error;
    for (const auto &opt : ScoreService::courseOptions(m_user, &error))
        m_courseCombo->addItem(opt.second, opt.first);

    m_gradeCombo = new QComboBox(this);
    m_gradeCombo->addItem(QStringLiteral("全部年级"));
    for (const QString &g : StudentService::gradeOptions(&error))
        m_gradeCombo->addItem(g);

    m_examCombo = new QComboBox(this);
    m_examCombo->addItem(QStringLiteral("全部考试"), QString());
    m_examCombo->addItem(QStringLiteral("期中"), QStringLiteral("期中"));
    m_examCombo->addItem(QStringLiteral("期末"), QStringLiteral("期末"));
    m_examCombo->addItem(QStringLiteral("补考"), QStringLiteral("补考"));

    m_statusCombo = new QComboBox(this);
    m_statusCombo->addItem(QStringLiteral("全部状态"), ScoreService::All);
    m_statusCombo->addItem(QStringLiteral("待录入"), ScoreService::Pending);
    m_statusCombo->addItem(QStringLiteral("已录入"), ScoreService::Recorded);

    auto *searchButton = new QPushButton(QStringLiteral("查 询"), this);
    auto *resetButton = new QPushButton(QStringLiteral("重 置"), this);

    auto *filterLayout = new QHBoxLayout;
    filterLayout->addWidget(new QLabel(QStringLiteral("学号:"), this));
    filterLayout->addWidget(m_noEdit);
    filterLayout->addWidget(new QLabel(QStringLiteral("姓名:"), this));
    filterLayout->addWidget(m_nameEdit);
    filterLayout->addWidget(new QLabel(QStringLiteral("课程:"), this));
    filterLayout->addWidget(m_courseCombo);
    filterLayout->addWidget(new QLabel(QStringLiteral("年级:"), this));
    filterLayout->addWidget(m_gradeCombo);
    filterLayout->addWidget(new QLabel(QStringLiteral("考试:"), this));
    filterLayout->addWidget(m_examCombo);
    filterLayout->addWidget(new QLabel(QStringLiteral("状态:"), this));
    filterLayout->addWidget(m_statusCombo);
    filterLayout->addWidget(searchButton);
    filterLayout->addWidget(resetButton);
    filterLayout->addStretch();

    // ---- 操作区 ----
    m_editButton = new QPushButton(QStringLiteral("📝 录入成绩"), this);
    m_editButton->setEnabled(false);
    m_editButton->setVisible(m_canEdit);          // 学生隐藏
    auto *actionLayout = new QHBoxLayout;
    actionLayout->addWidget(m_editButton);
    actionLayout->addStretch();

    // ---- 表格 ----
    m_model = new QStandardItemModel(0, 8, this);
    m_model->setHorizontalHeaderLabels({
        QStringLiteral("学号"), QStringLiteral("姓名"), QStringLiteral("班级"),
        QStringLiteral("年级"), QStringLiteral("课程"), QStringLiteral("考试类型"),
        QStringLiteral("成绩"), QStringLiteral("考试日期")});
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
            this, &ScoreManagementWidget::onSearchClicked);
    connect(resetButton, &QPushButton::clicked,
            this, &ScoreManagementWidget::onResetClicked);
    connect(m_noEdit, &QLineEdit::returnPressed,
            this, &ScoreManagementWidget::onSearchClicked);
    connect(m_nameEdit, &QLineEdit::returnPressed,
            this, &ScoreManagementWidget::onSearchClicked);
    connect(m_courseCombo, &QComboBox::currentIndexChanged,
            this, &ScoreManagementWidget::onSearchClicked);
    connect(m_gradeCombo, &QComboBox::currentIndexChanged,
            this, &ScoreManagementWidget::onSearchClicked);
    connect(m_examCombo, &QComboBox::currentIndexChanged,
            this, &ScoreManagementWidget::onSearchClicked);
    connect(m_statusCombo, &QComboBox::currentIndexChanged,
            this, &ScoreManagementWidget::onSearchClicked);
    connect(m_pager, &PaginationBar::pageChanged,
            this, [this] { refresh(); });
    connect(m_editButton, &QPushButton::clicked,
            this, &ScoreManagementWidget::onEditClicked);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &ScoreManagementWidget::onSelectionChanged);
    // 双击行也可以直接录入
    connect(m_table, &QTableView::doubleClicked,
            this, &ScoreManagementWidget::onEditClicked);

    refresh();
}

/**
 * @brief 按当前条件 + 分页条页码查询成绩并填充表格 (待录入标红)
 */
void ScoreManagementWidget::refresh()
{
    QString error;
    m_total = 0;
    const QList<ScoreRecord> records = ScoreService::query(
        m_user,
        m_noEdit->text().trimmed(), m_nameEdit->text().trimmed(),
        m_courseCombo->currentData().toInt(),
        m_gradeCombo->currentIndex() <= 0 ? QString() : m_gradeCombo->currentText(),
        m_examCombo->currentData().toString(),
        static_cast<ScoreService::RecordStatus>(m_statusCombo->currentData().toInt()),
        m_pager->page(), m_pager->pageSize(), &m_total, &error);

    if (!error.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), error);
        return;
    }

    m_model->removeRows(0, m_model->rowCount());
    for (const ScoreRecord &r : records) {
        QList<QStandardItem *> row;
        for (const QString &text : {r.studentNo, r.studentName, r.className,
                                    r.grade(), r.courseNo + QStringLiteral("-") + r.courseName,
                                    r.examType, r.valueText(),
                                    r.examDate.isValid()
                                        ? r.examDate.toString(QStringLiteral("yyyy-MM-dd"))
                                        : QStringLiteral("--")}) {
            auto *item = new QStandardItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            // 未录入的行高亮提醒
            if (text == QStringLiteral("待录入"))
                item->setForeground(QBrush(QColor(0xd0, 0x3a, 0x3a)));
            row << item;
        }
        row.first()->setData(r.id, Qt::UserRole);   // score.id
        m_model->appendRow(row);
    }

    // 页码越界由 PaginationBar 统一收敛处理
    m_pager->setTotalCount(m_total);
}

/**
 * @brief 取选中行挂载的 score.id (未选中返回 0)
 */
int ScoreManagementWidget::selectedScoreId() const
{
    const QModelIndex index = m_table->currentIndex();
    if (!index.isValid())
        return 0;
    return index.siblingAtColumn(0).data(Qt::UserRole).toInt();
}

/**
 * @brief 选中行变化: 可编辑角色且有选中行时才允许录入
 */
void ScoreManagementWidget::onSelectionChanged()
{
    m_editButton->setEnabled(m_canEdit && selectedScoreId() != 0);
}

/**
 * @brief 查询按钮/回车/下拉切换: 跳回第 1 页 (分页条发出 pageChanged 刷新)
 */
void ScoreManagementWidget::onSearchClicked()
{
    m_pager->goTo(1);   // 总是发出 pageChanged, 已在第 1 页时也会刷新
}

/**
 * @brief 重置按钮: 清空全部查询条件并回第 1 页
 */
void ScoreManagementWidget::onResetClicked()
{
    m_noEdit->clear();
    m_nameEdit->clear();
    m_courseCombo->setCurrentIndex(0);
    m_gradeCombo->setCurrentIndex(0);
    m_examCombo->setCurrentIndex(0);
    m_statusCombo->setCurrentIndex(0);
    m_pager->goTo(1);
}

/**
 * @brief 录入成绩: 从当前行取记录回填对话框, 保存成功后刷新
 */
void ScoreManagementWidget::onEditClicked()
{
    if (!m_canEdit)
        return;
    const int scoreId = selectedScoreId();
    if (scoreId == 0)
        return;

    // 从当前行取回记录
    const int row = m_table->currentIndex().row();
    ScoreRecord r;
    r.id          = m_model->item(row, 0)->data(Qt::UserRole).toInt();
    r.studentNo   = m_model->item(row, 0)->text();
    r.studentName = m_model->item(row, 1)->text();
    r.className   = m_model->item(row, 2)->text();
    r.courseNo    = m_model->item(row, 4)->text().section(QStringLiteral("-"), 0, 0);
    r.courseName  = m_model->item(row, 4)->text().section(QStringLiteral("-"), 1);
    r.examType    = m_model->item(row, 5)->text();
    const QString valueText = m_model->item(row, 6)->text();
    r.hasValue = valueText != QStringLiteral("待录入");
    if (r.hasValue)
        r.value = valueText.toDouble();
    const QString dateText = m_model->item(row, 7)->text();
    if (dateText != QStringLiteral("--"))
        r.examDate = QDate::fromString(dateText, QStringLiteral("yyyy-MM-dd"));

    ScoreEditDialog dialog(r, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString error;
    if (!ScoreService::updateValue(r.id, dialog.hasValue(), dialog.value(),
                                   dialog.examDate(), &error)) {
        QMessageBox::critical(this, QStringLiteral("保存失败"), error);
        return;
    }
    refresh();
}
