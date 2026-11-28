#include "StudentDialog.h"

#include <QComboBox>      // 创建性别/班级下拉框
#include <QDateEdit>      // 创建入学日期控件
#include <QFormLayout>    // 六行表单布局
#include <QHBoxLayout>    // 按钮行的水平布局
#include <QLineEdit>      // 创建学号/姓名/电话输入框
#include <QMessageBox>    // 校验失败弹窗提示
#include <QPushButton>    // 保存/取消按钮
#include <QVBoxLayout>    // 主垂直布局

#include "services/StudentService.h"   // 加载班级下拉选项

/**
 * @brief 构造学生表单: 新增/编辑模式下回填初始值, 加载班级选项
 */
StudentDialog::StudentDialog(const Student &student, QWidget *parent)
    : QDialog(parent)
    , m_student(student)
    , m_isAddMode(student.id == 0)
{
    setWindowTitle(m_isAddMode ? QStringLiteral("新增学生")
                               : QStringLiteral("编辑学生"));
    setMinimumWidth(360);

    m_noEdit = new QLineEdit(m_student.studentNo, this);
    m_nameEdit = new QLineEdit(m_student.name, this);
    m_genderCombo = new QComboBox(this);
    m_genderCombo->addItems({QStringLiteral("男"), QStringLiteral("女")});
    m_genderCombo->setCurrentText(m_student.gender.isEmpty()
                                      ? QStringLiteral("男") : m_student.gender);
    m_classCombo = new QComboBox(this);
    QString error;
    const auto classes = StudentService::classOptions(&error);
    for (const auto &opt : classes)
        m_classCombo->addItem(opt.second, opt.first);   // 显示名, userData=id
    m_phoneEdit = new QLineEdit(m_student.phone, this);
    m_phoneEdit->setPlaceholderText(QStringLiteral("11 位手机号"));
    m_dateEdit = new QDateEdit(m_student.enrollmentDate.isValid()
                                   ? m_student.enrollmentDate
                                   : QDate::currentDate(), this);
    m_dateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dateEdit->setCalendarPopup(true);

    // 编辑模式: 选中所属班级
    for (int i = 0; i < m_classCombo->count(); ++i) {
        if (m_classCombo->itemData(i).toInt() == m_student.classId) {
            m_classCombo->setCurrentIndex(i);
            break;
        }
    }

    auto *form = new QFormLayout;
    form->addRow(QStringLiteral("学    号:"), m_noEdit);
    form->addRow(QStringLiteral("姓    名:"), m_nameEdit);
    form->addRow(QStringLiteral("性    别:"), m_genderCombo);
    form->addRow(QStringLiteral("班    级:"), m_classCombo);
    form->addRow(QStringLiteral("电    话:"), m_phoneEdit);
    form->addRow(QStringLiteral("入学日期:"), m_dateEdit);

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

    connect(okButton, &QPushButton::clicked, this, &StudentDialog::onAccepted);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
}

/**
 * @brief 保存前校验: 学号/姓名非空 + 学号格式, 通过后回填实体并关闭窗口
 */
void StudentDialog::onAccepted()
{
    const QString no = m_noEdit->text().trimmed();
    const QString name = m_nameEdit->text().trimmed();
    if (no.isEmpty() || name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("学号和姓名不能为空"));
        return;
    }
    if (!no.startsWith(QLatin1String("20")) || no.length() < 4) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("学号格式应为年级(4位年份)+序号, 如 2021001"));
        return;
    }

    m_student.studentNo      = no;
    m_student.name           = name;
    m_student.gender         = m_genderCombo->currentText();
    m_student.classId        = m_classCombo->currentData().toInt();
    m_student.className      = m_classCombo->currentText();
    m_student.phone          = m_phoneEdit->text().trimmed();
    m_student.enrollmentDate = m_dateEdit->date();
    accept();
}
