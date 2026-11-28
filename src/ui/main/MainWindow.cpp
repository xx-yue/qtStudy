#include "MainWindow.h"

#include <QLabel>          // 占位页文字
#include <QListWidget>     // 创建左侧模块列表
#include <QSplitter>       // 左右分栏布局
#include <QStackedWidget>  // 创建右侧模块页面容器
#include <QStatusBar>      // 底部状态栏显示当前用户信息

#include "core/DatabaseManager.h"        // 状态栏显示实际数据库连接信息
#include "ui/student/StudentManagementWidget.h"   // admin - 学生管理模块
#include "ui/score/ScoreManagementWidget.h"       // admin/teacher/student - 成绩页面(按角色复用)
#include "ui/teacher/TeacherManagementWidget.h"   // admin - 教师管理模块
#include "ui/teacher/MyCoursesWidget.h"           // teacher - 我的课程模块
#include "ui/course/CourseManagementWidget.h"     // admin - 课程管理模块
#include "ui/enroll/EnrollmentManagementWidget.h" // admin - 选课管理模块
#include "ui/enroll/MyEnrollmentsWidget.h"        // student - 我的选课模块
#include "ui/enroll/CourseGrabWidget.h"           // student - 选课中心(抢课)模块
#include "ui/user/UserManagementWidget.h"         // admin - 用户管理模块
#include "models/SysUser.h"                       // 用户管理页需要当前登录账号(防自删)

namespace {

/// 占位页面：后续每个模块(学生管理/成绩录入...)替换为真正的 QWidget
QWidget *makePlaceholder(const QString &text)
{
    auto *label = new QLabel(text);
    label->setAlignment(Qt::AlignCenter);
    label->setStyleSheet(QStringLiteral("font-size: 18px; color: #888;"));
    return label;
}

/** 模块定义: 名称 + 拥有该模块的角色 (空表示全部可见) */
struct ModuleInfo {
    QString name;
    QString role;
};
}  // namespace

/**
 * @brief 构造主窗口: 搭建左右分栏, 按角色装载模块并初始化状态栏
 */
MainWindow::MainWindow(const User &user, QWidget *parent)
    : QMainWindow(parent)
    , m_user(user)
{
    setWindowTitle(QStringLiteral("学生成绩管理系统 - %1 [%2]")
                       .arg(m_user.realName, m_user.roleText()));
    resize(1000, 640);

    m_moduleList = new QListWidget(this);
    m_moduleList->setFixedWidth(180);
    m_moduleList->setStyleSheet(QStringLiteral(
        "QListWidget::item { padding: 10px 6px; }"));

    m_stack = new QStackedWidget(this);

    auto *splitter = new QSplitter(this);
    splitter->addWidget(m_moduleList);
    splitter->addWidget(m_stack);
    setCentralWidget(splitter);

    setupModules();

    connect(m_moduleList, &QListWidget::currentRowChanged,
            this, &MainWindow::switchModule);
    if (m_moduleList->count() > 0)
        m_moduleList->setCurrentRow(0);

    statusBar()->showMessage(QStringLiteral(
        "当前用户: %1 (%2)  |  数据库: %3")
        .arg(m_user.realName, m_user.roleText(),
             DatabaseManager::instance().connectionDescription()));
}

/**
 * @brief 按登录角色创建对应的功能模块页面 (名称 -> 页面的路由表)
 */
void MainWindow::setupModules()
{
    // 模块权限划分: admin 全部可见; teacher 仅成绩相关; student 仅查询
    static const QList<ModuleInfo> modules = {
        { QStringLiteral("学生管理"),   "admin"   },
        { QStringLiteral("教师管理"),   "admin"   },
        { QStringLiteral("课程管理"),   "admin"   },
        { QStringLiteral("选课管理"),   "admin"   },
        { QStringLiteral("成绩管理"),   "admin"   },
        { QStringLiteral("用户管理"),   "admin"   },
        { QStringLiteral("我的课程"),   "teacher" },
        { QStringLiteral("成绩录入"),   "teacher" },
        { QStringLiteral("选课中心"),   "student" },
        { QStringLiteral("我的选课"),   "student" },
        { QStringLiteral("我的成绩"),   "student" },
    };

    for (const ModuleInfo &mod : modules) {
        if (mod.role.isEmpty() || mod.role == m_user.role) {
            m_moduleList->addItem(mod.name);
            if (mod.name == QStringLiteral("学生管理")) {
                m_stack->addWidget(new StudentManagementWidget(this));
            } else if (mod.name == QStringLiteral("成绩管理")
                       || mod.name == QStringLiteral("成绩录入")
                       || mod.name == QStringLiteral("我的成绩")) {
                // 同一界面按角色复用: admin 全库 / teacher 本人所授课程 / student 本人只读
                m_stack->addWidget(new ScoreManagementWidget(m_user, this));
            } else if (mod.name == QStringLiteral("教师管理")) {
                m_stack->addWidget(new TeacherManagementWidget(this));
            } else if (mod.name == QStringLiteral("我的课程")) {
                m_stack->addWidget(new MyCoursesWidget(m_user, this));
            } else if (mod.name == QStringLiteral("课程管理")) {
                m_stack->addWidget(new CourseManagementWidget(this));
            } else if (mod.name == QStringLiteral("选课管理")) {
                m_stack->addWidget(new EnrollmentManagementWidget(this));
            } else if (mod.name == QStringLiteral("选课中心")) {
                m_stack->addWidget(new CourseGrabWidget(m_user, this));
            } else if (mod.name == QStringLiteral("我的选课")) {
                m_stack->addWidget(new MyEnrollmentsWidget(m_user, this));
            } else if (mod.name == QStringLiteral("用户管理")) {
                SysUserRecord current;
                current.id        = m_user.id;
                current.username  = m_user.username;
                current.realName  = m_user.realName;
                current.role      = m_user.role;
                m_stack->addWidget(new UserManagementWidget(current, this));
            } else {
                m_stack->addWidget(makePlaceholder(
                    QStringLiteral("「%1」模块 - 建设中...").arg(mod.name)));
            }
        }
    }
}

/**
 * @brief 左侧列表切换 -> 右侧堆栈页切换
 */
void MainWindow::switchModule(int index)
{
    if (index >= 0 && index < m_stack->count())
        m_stack->setCurrentIndex(index);
}
