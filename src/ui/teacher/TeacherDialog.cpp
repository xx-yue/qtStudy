#include "TeacherDialog.h"

#include <QComboBox>     // 创建性别下拉框
#include <QFormLayout>   // 五行表单布局
#include <QHBoxLayout>   // 按钮行的水平布局
#include <QLineEdit>     // 创建工号/姓名/职称/电话输入框
#include <QMessageBox>   // 校验失败弹窗提示
#include <QPushButton>   // 保存/取消按钮
#include <QVBoxLayout>   // 主垂直布局

/**
 * @brief 构造教师表单: 新增/编辑模式下回填初始值
 */
TeacherDialog::TeacherDialog(const Teacher &teacher, QWidget *parent)
    : QDialog(parent)
    , m_teacher(teacher)
{
    setWindowTitle(teacher.id == 0 ? QStringLiteral("新增教师")
                                   : QStringLiteral("编辑教师"));
    setMinimumWidth(340);

    m_noEdit = new QLineEdit(m_teacher.teacherNo, this);
    m_noEdit->setPlaceholderText(QStringLiteral("如 T003"));
    m_nameEdit = new QLineEdit(m_teacher.name, this);
    m_genderCombo = new QComboBox(this);
    m_genderCombo->addItems({QStringLiteral("男"), QStringLiteral("女")});
    m_genderCombo->setCurrentText(m_teacher.gender.isEmpty()
                                      ? QStringLiteral("男") : m_teacher.gender);
    m_titleEdit = new QLineEdit(m_teacher.title, this);
    m_titleEdit->setPlaceholderText(QStringLiteral("如 讲师 / 副教授 / 教授"));
    m_phoneEdit = new QLineEdit(m_teacher.phone, this);

    auto *form = new QFormLayout;
    form->addRow(QStringLiteral("工    号:"), m_noEdit);
    form->addRow(QStringLiteral("姓    名:"), m_nameEdit);
    form->addRow(QStringLiteral("性    别:"), m_genderCombo);
    form->addRow(QStringLiteral("职    称:"), m_titleEdit);
    form->addRow(QStringLiteral("电    话:"), m_phoneEdit);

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

    connect(okButton, &QPushButton::clicked, this, &TeacherDialog::onAccepted);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
}

/**
 * @brief 保存前校验: 工号/姓名非空, 通过后回填实体并关闭窗口
 */
void TeacherDialog::onAccepted()
{
    const QString no = m_noEdit->text().trimmed();
    const QString name = m_nameEdit->text().trimmed();
    if (no.isEmpty() || name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("工号和姓名不能为空"));
        return;
    }

    m_teacher.teacherNo = no;
    m_teacher.name      = name;
    m_teacher.gender    = m_genderCombo->currentText();
    m_teacher.title     = m_titleEdit->text().trimmed();
    m_teacher.phone     = m_phoneEdit->text().trimmed();
    accept();
}
