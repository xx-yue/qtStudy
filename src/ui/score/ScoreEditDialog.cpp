#include "ScoreEditDialog.h"

#include <QDateEdit>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

ScoreEditDialog::ScoreEditDialog(const ScoreRecord &record, QWidget *parent)
    : QDialog(parent)
    , m_record(record)
{
    setWindowTitle(QStringLiteral("录入成绩"));
    setMinimumWidth(380);

    // 上下文说明, 防止录错人
    auto *contextLabel = new QLabel(QStringLiteral(
        "学生: %1(%2)  %3\n课程: %4-%5  考试: %6")
        .arg(record.studentName, record.studentNo, record.className,
             record.courseNo, record.courseName, record.examType), this);
    contextLabel->setStyleSheet(QStringLiteral(
        "background: #f0f4fa; padding: 8px; border-radius: 4px;"));

    m_valueEdit = new QLineEdit(this);
    m_valueEdit->setPlaceholderText(QStringLiteral("0 ~ 100, 留空表示未录入"));
    if (record.hasValue)
        m_valueEdit->setText(QString::number(record.value, 'f', 1));
    // 只允许数字和小数点
    m_valueEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral(R"(^\d{1,3}(\.\d{1})?$)")), this));

    m_dateEdit = new QDateEdit(
        record.examDate.isValid() ? record.examDate : QDate::currentDate(), this);
    m_dateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dateEdit->setCalendarPopup(true);

    auto *form = new QFormLayout;
    form->addRow(QStringLiteral("成    绩:"), m_valueEdit);
    form->addRow(QStringLiteral("考试日期:"), m_dateEdit);

    auto *okButton = new QPushButton(QStringLiteral("保 存"), this);
    okButton->setDefault(true);
    auto *cancelButton = new QPushButton(QStringLiteral("取 消"), this);
    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(okButton);
    buttonLayout->addWidget(cancelButton);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(contextLabel);
    mainLayout->addLayout(form);
    mainLayout->addLayout(buttonLayout);

    connect(okButton, &QPushButton::clicked, this, &ScoreEditDialog::onAccepted);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
}

void ScoreEditDialog::onAccepted()
{
    const QString text = m_valueEdit->text().trimmed();
    if (!text.isEmpty()) {
        bool ok = false;
        const double v = text.toDouble(&ok);
        if (!ok || v < 0 || v > 100) {
            QMessageBox::warning(this, QStringLiteral("提示"),
                                 QStringLiteral("成绩必须在 0 ~ 100 之间"));
            return;
        }
        m_hasValue = true;
        m_value = v;
    } else {
        m_hasValue = false;   // 留空 = 清空成绩, 恢复待录入
        m_value = 0;
    }
    m_date = m_dateEdit->date();
    accept();
}
