#include "CourseDetailDialog.h"

#include <QBrush>                 // 不及格分数红色前景
#include <QColor>                 // 着色用的颜色值
#include <QHeaderView>            // 表头列宽模式
#include <QLabel>                 // 人数统计标签
#include <QMessageBox>            // 查询失败弹窗
#include <QStandardItemModel>     // 创建名单表格数据模型
#include <QTableView>             // 创建名单表格视图
#include <QVBoxLayout>            // 主垂直布局

#include "services/EnrollmentService.h"   // 选课人员名单数据
#include "services/ScoreService.h"        // 不及格名单数据

/**
 * @brief 构造名单对话框: 按模式加载选课名单或不及格名单
 */
CourseDetailDialog::CourseDetailDialog(const Course &course, Mode mode,
                                       QWidget *parent)
    : QDialog(parent)
    , m_course(course)
    , m_mode(mode)
{
    setWindowTitle(m_mode == EnrolledList
                       ? QStringLiteral("选课人员名单 - %1 %2")
                             .arg(course.courseNo, course.courseName)
                       : QStringLiteral("不及格名单 - %1 %2")
                             .arg(course.courseNo, course.courseName));
    resize(560, 480);

    m_infoLabel = new QLabel(this);

    m_model = new QStandardItemModel(0, 0, this);
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(m_infoLabel);
    mainLayout->addWidget(m_table);

    if (m_mode == EnrolledList)
        loadEnrolledList();
    else
        loadFailList();
}

/**
 * @brief 加载选课人员名单 (学号/姓名/班级/选课日期, 最多 200 条)
 */
void CourseDetailDialog::loadEnrolledList()
{
    QString error;
    int total = 0;
    const QList<EnrollmentRecord> records = EnrollmentService::enrolledList(
        m_course.id, 1, 200, &total, &error);
    if (!error.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), error);
        return;
    }

    m_model->setHorizontalHeaderLabels({QStringLiteral("学号"), QStringLiteral("姓名"),
                                        QStringLiteral("班级"), QStringLiteral("选课日期")});
    for (const EnrollmentRecord &r : records) {
        QList<QStandardItem *> row;
        for (const QString &text : {r.studentNo, r.studentName, r.className,
                                    r.selectDate.toString(QStringLiteral("yyyy-MM-dd"))}) {
            auto *item = new QStandardItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            row << item;
        }
        m_model->appendRow(row);
    }
    m_infoLabel->setText(QStringLiteral("「%1 %2」选课人数: %3")
                             .arg(m_course.courseNo, m_course.courseName)
                             .arg(total));
}

/**
 * @brief 加载不及格名单 (<60 分, 分数红色, 无人不及格时给出提示)
 */
void CourseDetailDialog::loadFailList()
{
    QString error;
    const QList<ScoreRecord> records = ScoreService::failList(m_course.id, &error);
    if (!error.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), error);
        return;
    }

    m_model->setHorizontalHeaderLabels({QStringLiteral("学号"), QStringLiteral("姓名"),
                                        QStringLiteral("班级"), QStringLiteral("考试类型"),
                                        QStringLiteral("成绩")});
    for (const ScoreRecord &r : records) {
        QList<QStandardItem *> row;
        for (const QString &text : {r.studentNo, r.studentName, r.className,
                                    r.examType, r.valueText()}) {
            auto *item = new QStandardItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            item->setForeground(QBrush(QColor(0xd0, 0x3a, 0x3a)));
            row << item;
        }
        m_model->appendRow(row);
    }
    m_infoLabel->setText(QStringLiteral(
        "「%1 %2」不及格 %3 人").arg(m_course.courseNo, m_course.courseName)
        .arg(records.size()));
    if (records.isEmpty())
        m_infoLabel->setText(QStringLiteral(
            "「%1 %2」没有不及格学生 👍").arg(m_course.courseNo, m_course.courseName));
}
