#include "UserManagementWidget.h"

#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardItemModel>
#include <QTableView>
#include <QVBoxLayout>

#include "services/UserManageService.h"
#include "ui/common/PaginationBar.h"
#include "ui/user/UserDialog.h"

namespace {
QString roleDisplay(const QString &role)
{
    if (role == QLatin1String("admin"))   return QStringLiteral("管理员");
    if (role == QLatin1String("teacher")) return QStringLiteral("教师");
    return QStringLiteral("学生");
}
}  // namespace

UserManagementWidget::UserManagementWidget(const SysUserRecord &currentUser,
                                           QWidget *parent)
    : QWidget(parent)
    , m_currentUser(currentUser)
{
    // ---- 查询区 ----
    m_keywordEdit = new QLineEdit(this);
    m_keywordEdit->setPlaceholderText(QStringLiteral("按用户名或姓名查询"));
    m_keywordEdit->setFixedWidth(220);
    m_roleCombo = new QComboBox(this);
    m_roleCombo->addItem(QStringLiteral("全部角色"), QString());
    m_roleCombo->addItem(QStringLiteral("管理员"), QStringLiteral("admin"));
    m_roleCombo->addItem(QStringLiteral("教师"),   QStringLiteral("teacher"));
    m_roleCombo->addItem(QStringLiteral("学生"),   QStringLiteral("student"));
    auto *searchButton = new QPushButton(QStringLiteral("查 询"), this);
    auto *resetButton = new QPushButton(QStringLiteral("重 置"), this);

    auto *filterLayout = new QHBoxLayout;
    filterLayout->addWidget(m_keywordEdit);
    filterLayout->addWidget(new QLabel(QStringLiteral("角色:"), this));
    filterLayout->addWidget(m_roleCombo);
    filterLayout->addWidget(searchButton);
    filterLayout->addWidget(resetButton);
    filterLayout->addStretch();

    // ---- 操作区 ----
    m_addButton = new QPushButton(QStringLiteral("➕ 新增"), this);
    m_editButton = new QPushButton(QStringLiteral("✏ 编辑"), this);
    m_resetPwdButton = new QPushButton(QStringLiteral("🔑 重置密码"), this);
    m_toggleButton = new QPushButton(QStringLiteral("禁用"), this);
    m_deleteButton = new QPushButton(QStringLiteral("🗑 删除"), this);
    m_editButton->setEnabled(false);
    m_resetPwdButton->setEnabled(false);
    m_toggleButton->setEnabled(false);
    m_deleteButton->setEnabled(false);
    auto *actionLayout = new QHBoxLayout;
    actionLayout->addWidget(m_addButton);
    actionLayout->addWidget(m_editButton);
    actionLayout->addWidget(m_resetPwdButton);
    actionLayout->addWidget(m_toggleButton);
    actionLayout->addWidget(m_deleteButton);
    actionLayout->addStretch();

    // ---- 表格 ----
    m_model = new QStandardItemModel(0, 6, this);
    m_model->setHorizontalHeaderLabels({
        QStringLiteral("用户名"), QStringLiteral("真实姓名"), QStringLiteral("角色"),
        QStringLiteral("关联对象"), QStringLiteral("状态"), QStringLiteral("创建时间")});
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
            this, &UserManagementWidget::onSearchClicked);
    connect(resetButton, &QPushButton::clicked,
            this, &UserManagementWidget::onResetClicked);
    connect(m_keywordEdit, &QLineEdit::returnPressed,
            this, &UserManagementWidget::onSearchClicked);
    connect(m_roleCombo, &QComboBox::currentIndexChanged,
            this, &UserManagementWidget::onSearchClicked);
    connect(m_pager, &PaginationBar::pageChanged,
            this, [this] { refresh(); });
    connect(m_addButton, &QPushButton::clicked,
            this, &UserManagementWidget::onAddClicked);
    connect(m_editButton, &QPushButton::clicked,
            this, &UserManagementWidget::onEditClicked);
    connect(m_resetPwdButton, &QPushButton::clicked,
            this, &UserManagementWidget::onResetPwdClicked);
    connect(m_toggleButton, &QPushButton::clicked,
            this, &UserManagementWidget::onToggleStatusClicked);
    connect(m_deleteButton, &QPushButton::clicked,
            this, &UserManagementWidget::onDeleteClicked);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &UserManagementWidget::onSelectionChanged);

    refresh();
}

void UserManagementWidget::refresh()
{
    QString error;
    m_total = 0;
    const QList<SysUserRecord> users = UserManageService::query(
        m_keywordEdit->text().trimmed(),
        m_roleCombo->currentData().toString(),
        m_pager->page(), m_pager->pageSize(), &m_total, &error);
    if (!error.isEmpty()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), error);
        return;
    }

    m_model->removeRows(0, m_model->rowCount());
    for (const SysUserRecord &u : users) {
        QList<QStandardItem *> row;
        for (const QString &text : {u.username, u.realName, roleDisplay(u.role),
                                    u.refText.isEmpty() ? QStringLiteral("--") : u.refText,
                                    u.active ? QStringLiteral("启用") : QStringLiteral("禁用"),
                                    u.createdAt}) {
            auto *item = new QStandardItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            row << item;
        }
        row.first()->setData(u.id, Qt::UserRole);
        // 禁用账号标红
        if (!u.active)
            for (auto *item : row)
                item->setForeground(QBrush(QColor(0xd0, 0x3a, 0x3a)));
        m_model->appendRow(row);
    }

    // 页码越界由 PaginationBar 统一收敛处理
    m_pager->setTotalCount(m_total);
}

int UserManagementWidget::selectedUserId() const
{
    const QModelIndex index = m_table->currentIndex();
    return index.isValid()
               ? index.siblingAtColumn(0).data(Qt::UserRole).toInt() : 0;
}

QString UserManagementWidget::roleText(const QString &role) const
{
    return roleDisplay(role);
}

void UserManagementWidget::onSelectionChanged()
{
    const bool has = selectedUserId() != 0;
    m_editButton->setEnabled(has);
    m_resetPwdButton->setEnabled(has);
    m_toggleButton->setEnabled(has);
    m_deleteButton->setEnabled(has);
    if (has) {
        const int row = m_table->currentIndex().row();
        const bool active = m_model->item(row, 4)->text() == QStringLiteral("启用");
        m_toggleButton->setText(active ? QStringLiteral("禁用") : QStringLiteral("启用"));
        // 不能对自己禁用/删除
        const bool isSelf = m_model->item(row, 0)->text() == m_currentUser.username;
        m_toggleButton->setEnabled(!isSelf);
        m_deleteButton->setEnabled(!isSelf);
    }
}

void UserManagementWidget::onSearchClicked() { m_pager->goTo(1); }

void UserManagementWidget::onResetClicked()
{
    m_keywordEdit->clear();
    m_roleCombo->setCurrentIndex(0);
    m_pager->goTo(1);
}

void UserManagementWidget::onAddClicked()
{
    UserDialog dialog(SysUserRecord(), this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    QString error;
    if (!UserManageService::add(dialog.user().username, dialog.password(),
                                dialog.user().realName, dialog.user().role,
                                dialog.user().refId, &error)) {
        QMessageBox::critical(this, QStringLiteral("新增失败"), error);
        return;
    }
    QMessageBox::information(this, QStringLiteral("成功"),
                             QStringLiteral("用户 %1 已创建, 初始密码已加密存储")
                                 .arg(dialog.user().username));
    m_pager->goTo(1);
}

void UserManagementWidget::onEditClicked()
{
    const int row = m_table->currentIndex().row();
    if (row < 0)
        return;
    SysUserRecord u;
    u.id       = m_model->item(row, 0)->data(Qt::UserRole).toInt();
    u.username = m_model->item(row, 0)->text();
    u.realName = m_model->item(row, 1)->text();
    u.role     = m_model->item(row, 2)->text() == roleDisplay(QStringLiteral("admin"))
                     ? QStringLiteral("admin")
                     : (m_model->item(row, 2)->text() == roleDisplay(QStringLiteral("teacher"))
                            ? QStringLiteral("teacher") : QStringLiteral("student"));
    u.refText  = m_model->item(row, 3)->text();
    // refId 通过关联文本回填
    QString error;
    for (const auto &opt : UserManageService::personOptions(u.role, &error)) {
        if (opt.second == u.refText) { u.refId = opt.first; break; }
    }

    UserDialog dialog(u, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    if (!UserManageService::update(u.id, dialog.user().realName,
                                   dialog.user().role, dialog.user().refId, &error)) {
        QMessageBox::critical(this, QStringLiteral("编辑失败"), error);
        return;
    }
    refresh();
}

void UserManagementWidget::onResetPwdClicked()
{
    const int id = selectedUserId();
    if (id == 0)
        return;
    const int row = m_table->currentIndex().row();
    const QString username = m_model->item(row, 0)->text();

    bool ok = false;
    const QString newPwd = QInputDialog::getText(
        this, QStringLiteral("重置密码"),
        QStringLiteral("为用户 %1 设置新密码:").arg(username),
        QLineEdit::Password, QString(), &ok);
    if (!ok)
        return;
    if (newPwd.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("密码不能为空"));
        return;
    }
    QString error;
    if (!UserManageService::resetPassword(id, newPwd, &error)) {
        QMessageBox::critical(this, QStringLiteral("重置失败"), error);
        return;
    }
    QMessageBox::information(this, QStringLiteral("成功"),
                             QStringLiteral("密码已重置 (SHA256 加密存储)"));
}

void UserManagementWidget::onToggleStatusClicked()
{
    const int id = selectedUserId();
    if (id == 0)
        return;
    const int row = m_table->currentIndex().row();
    const QString username = m_model->item(row, 0)->text();
    const bool active = m_model->item(row, 4)->text() == QStringLiteral("启用");

    QString error;
    if (!UserManageService::setStatus(id, !active, &error)) {
        QMessageBox::critical(this, QStringLiteral("操作失败"), error);
        return;
    }
    refresh();
}

void UserManagementWidget::onDeleteClicked()
{
    const int id = selectedUserId();
    if (id == 0)
        return;
    const int row = m_table->currentIndex().row();
    const QString username = m_model->item(row, 0)->text();

    const auto answer = QMessageBox::question(
        this, QStringLiteral("确认删除"),
        QStringLiteral("确定删除用户 %1 吗?").arg(username),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QString error;
    if (!UserManageService::remove(id, &error)) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), error);
        return;
    }
    refresh();
}
