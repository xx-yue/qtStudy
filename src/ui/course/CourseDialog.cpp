#include "CourseDialog.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "services/TeacherService.h"

CourseDialog::CourseDialog(const Course &course, int fixedTeacherId,
                           QWidget *parent)
    : QDialog(parent)
    , m_course(course)
    , m_fixedTeacherId(fixedTeacherId)
{
    setWindowTitle(course.id == 0 ? QStringLiteral("新增课程")
                                  : QStringLiteral("编辑课程"));
    setMinimumWidth(360);

    m_noEdit = new QLineEdit(m_course.courseNo, this);
    m_noEdit->setPlaceholderText(QStringLiteral("如 C007"));
    m_nameEdit = new QLineEdit(m_course.courseName, this);

    m_creditSpin = new QDoubleSpinBox(this);
    m_creditSpin->setRange(0.5, 20.0);
    m_creditSpin->setSingleStep(0.5);
    m_creditSpin->setValue(m_course.credit > 0 ? m_course.credit : 2.0);

    m_hoursSpin = new QSpinBox(this);
    m_hoursSpin->setRange(8, 200);
    m_hoursSpin->setSingleStep(8);
    m_hoursSpin->setValue(m_course.hours > 0 ? m_course.hours : 32);

    m_teacherCombo = new QComboBox(this);
    m_teacherCombo->addItem(QStringLiteral("未分配"), 0);
    QString error;
    for (const auto &opt : TeacherService::options(&error))
        m_teacherCombo->addItem(opt.second, opt.first);
    // 教师端创建课程: 锁定授课教师为自己
    if (m_fixedTeacherId > 0) {
        for (int i = 0; i < m_teacherCombo->count(); ++i) {
            if (m_teacherCombo->itemData(i).toInt() == m_fixedTeacherId) {
                m_teacherCombo->setCurrentIndex(i);
                break;
            }
        }
        m_teacherCombo->setEnabled(false);
    } else {
        for (int i = 0; i < m_teacherCombo->count(); ++i) {
            if (m_teacherCombo->itemData(i).toInt() == m_course.teacherId) {
                m_teacherCombo->setCurrentIndex(i);
                break;
            }
        }
    }

    m_semesterEdit = new QLineEdit(m_course.semester, this);
    m_semesterEdit->setPlaceholderText(QStringLiteral("如 2026-2027-1"));

    m_capacitySpin = new QSpinBox(this);
    m_capacitySpin->setRange(1, 500);
    m_capacitySpin->setValue(m_course.capacity > 0 ? m_course.capacity : 30);

    auto *form = new QFormLayout;
    form->addRow(QStringLiteral("课程编号:"), m_noEdit);
    form->addRow(QStringLiteral("课程名称:"), m_nameEdit);
    form->addRow(QStringLiteral("学    分:"), m_creditSpin);
    form->addRow(QStringLiteral("学    时:"), m_hoursSpin);
    form->addRow(QStringLiteral("授课教师:"), m_teacherCombo);
    form->addRow(QStringLiteral("开课学期:"), m_semesterEdit);
    form->addRow(QStringLiteral("课程容量:"), m_capacitySpin);

    auto *okButton = new QPushButton(QStringLiteral("保 存"), this);
    okButton->setDefault(true);
    auto *cancelButton = new QPushButton(QStringLiteral("取 消"), this);
    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(okButton);
    buttonLayout->addWidget(cancelButton);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(form);
    mainLayout->addLayout(buttonLayout);

    connect(okButton, &QPushButton::clicked, this, &CourseDialog::onAccepted);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
}

void CourseDialog::onAccepted()
{
    const QString no = m_noEdit->text().trimmed();
    const QString name = m_nameEdit->text().trimmed();
    if (no.isEmpty() || name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("课程编号和名称不能为空"));
        return;
    }

    m_course.courseNo   = no;
    m_course.courseName = name;
    m_course.credit     = m_creditSpin->value();
    m_course.hours      = m_hoursSpin->value();
    if (m_fixedTeacherId > 0) {
        m_course.teacherId = m_fixedTeacherId;   // 教师端锁定为自己
    } else {
        m_course.teacherId = m_teacherCombo->currentData().toInt();
    }
    m_course.semester   = m_semesterEdit->text().trimmed();
    m_course.capacity   = m_capacitySpin->value();
    accept();
}
