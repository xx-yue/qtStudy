#pragma once

#include <QMainWindow>

#include "models/User.h"

class QListWidget;
class QStackedWidget;

/**
 * @brief 主窗口（界面层）：按登录角色装载功能模块
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(const User &user, QWidget *parent = nullptr);

private:
    void setupModules();              ///< 按角色填充左侧模块列表
    void switchModule(int index);     ///< 切换右侧模块页面

    User m_user;
    QListWidget *m_moduleList = nullptr;
    QStackedWidget *m_stack = nullptr;
};
