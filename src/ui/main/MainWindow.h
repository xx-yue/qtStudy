#pragma once

#include <QMainWindow>   // 本类继承 QMainWindow(带菜单/状态栏的主窗口)
#include "models/User.h" // 登录用户信息, 决定装载哪些模块

class QListWidget;        // 前向声明: 左侧模块列表
class QStackedWidget;     // 前向声明: 右侧模块页面容器

/**
 * @brief 主窗口（界面层）：按登录角色装载功能模块
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /// 构造主窗口 (user 为登录成功后的用户信息)
    explicit MainWindow(const User &user, QWidget *parent = nullptr);

private:
    void setupModules();              ///< 按角色填充左侧模块列表
    void switchModule(int index);     ///< 切换右侧模块页面

    User m_user;                      ///< 当前登录用户
    QListWidget *m_moduleList;        ///< 左侧模块列表
    QStackedWidget *m_stack;          ///< 右侧模块页面容器
};
