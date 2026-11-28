#include "EnrollmentDialog.h"

#include <QComboBox>              // 年级筛选下拉框
#include <QHBoxLayout>            // 查询区/按钮区水平布局
#include <QHeaderView>            // 表头列宽模式
#include <QLabel>                 // 人数统计标签
#include <QLineEdit>              // 创建学号/姓名查询框
#include <QMessageBox>            // 查询失败/未选中提示
#include <QPushButton>            // 查询/确认选课/取消按钮
#include <QStandardItemModel>     // 创建列表数据模型
#include <QTableView>             // 创建学生列表表格
#include <QVBoxLayout>            // 主垂直布局

#include "services/EnrollmentService.h"   // 查询未选课学生
#include "services/StudentService.h"      // 年级下拉选项

/**
 * @brief 构造添加选课对话框: 搭建搜索区/学生列表并完成首次加载
 */
EnrollmentDialog::EnrollmentDialog(int courseId, QWidget *parent)
    : QDialog(parent)
    , m_courseId(courseId)
{
    setWindowTitle(QStringLiteral("添加选课 - 选择学生"));
    resize(560, 480);

    m_noEdit = new QLineEdit(this);
    m_noEdit->setPlaceholderText(QStringLiteral("按学号查询"));
    m_noEdit->setFixedWidth(150);
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("按姓名查询"));
    m_nameEdit->setFixedWidth(150);
    m_gradeCombo = new QComboBox(this);
    m_gradeCombo->addItem(QStringLiteral("全部年级"));
    QString error;
    for (const QString &g : StudentService::gradeOptions(&error))
        m_gradeCombo->addItem(g);
    auto *searchButton = new QPushButton(QStringLiteral("查 询"), this);

    auto *filterLayout = new QHBoxLayout;
    filterLayout->addWidget(m_noEdit);
    filterLayout->addWidget(m_nameEdit);
    filterLayout->addWidget(m_gradeCombo);
    filterLayout->addWidget(searchButton);
    filterLayout->addStretch();

    m_countLabel = new QLabel(this);

    m_model = new QStandardItemModel(0, 4, this);
    m_model->setHorizontalHeaderLabels({QStringLiteral("学号"), QStringLiteral("姓名"),
                                        QStringLiteral("班级"), QStringLiteral("性别")});
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);

    auto *okButton = new QPushButton(QStringLiteral("确认选课"), this);
    okButton->setDefault(true);
    auto *cancelButton = new QPushButton(QStringLiteral("取 消"), this);
    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(okButton);
    buttonLayout->addWidget(cancelButton);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(filterLayout);
    mainLayout->addWidget(m_countLabel);
    mainLayout->addWidget(m_table);
    mainLayout->addLayout(buttonLayout);

    connect(searchButton, &QPushButton::clicked,
            this, &EnrollmentDialog::onSearchClicked);
    connect(m_noEdit, &QLineEdit::returnPressed,
            this, &EnrollmentDialog::onSearchClicked);
    connect(m_nameEdit, &QLineEdit::returnPressed,
            this, &EnrollmentDialog::onSearchClicked);
    connect(okButton, &QPushButton::clicked,
            this, &EnrollmentDialog::onAcceptClicked);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    // 双击行直接确认
    connect(m_table, &QTableView::doubleClicked,
            this, &EnrollmentDialog::onAcceptClicked);

    refresh();
}

/**
 * @brief 查询未选该课程的学生并填充列表 (前 100 条)
 */
void EnrollmentDialog::refresh()
{
    int total = 0;
    QString error;
    const QList<Student> students = EnrollmentService::notEnrolledList(
        m_courseId, m_noEdit->text().trimmed(), m_nameEdit->text().trimmed(),
        m_gradeCombo->currentIndex() <= 0 ? QString() : m_gradeCombo->currentText(),
        1, 100, &total, &error);
    if (!error.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), error);
        return;
    }

    m_studentId = 0;
    m_model->removeRows(0, m_model->rowCount());
    for (const Student &s : students) {
        QList<QStandardItem *> row;
        for (const QString &text : {s.studentNo, s.name, s.className, s.gender}) {
            auto *item = new QStandardItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            row << item;
        }
        row.first()->setData(s.id, Qt::UserRole);
        m_model->appendRow(row);
    }
    m_countLabel->setText(QStringLiteral("未选该课程的学生共 %1 人 (最多显示 100 条)")
                              .arg(total));
}

/**
 * @brief 查询按钮: 按当前条件重新搜索
 */
void EnrollmentDialog::onSearchClicked() { refresh(); }

/**
 * @brief 确认选课: 必须先选中一名学生, 取其 id 后关闭窗口
 */
void EnrollmentDialog::onAcceptClicked()
{
    const QModelIndex index = m_table->currentIndex();
    if (!index.isValid()) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("请先在列表中选择一名学生"));
        return;
    }
    m_studentId = index.siblingAtColumn(0).data(Qt::UserRole).toInt();
    accept();
}
