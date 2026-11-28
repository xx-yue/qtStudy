/**
 * @file main.cpp 程序入口
 *
 * 启动流程: 连接数据库(失败提示退出) -> 登录对话框 -> 按角色进入主窗口
 */
#include <QApplication>     // Qt 应用程序框架与事件循环
#include <QMessageBox>      // 数据库连接失败时弹出错误提示框

#include "core/DatabaseManager.h"   // 数据库连接单例, 启动时建立 MySQL 连接
#include "ui/login/LoginDialog.h"   // 登录对话框(所有角色进入系统的入口)
#include "ui/main/MainWindow.h"     // 登录成功后的主窗口(按角色装载模块)

/**
 * @brief 程序入口函数
 * @param argc 命令行参数个数
 * @param argv 命令行参数数组
 * @return 退出码: 0=正常退出, 1=数据库连接失败
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // 1. 先连数据库，连不上直接提示退出
    QString error;
    if (!DatabaseManager::instance().open(&error)) {
        QMessageBox::critical(nullptr, QStringLiteral("数据库连接失败"),
                              error);
        return 1;
    }

    // 2. 登录 (SHA256 密码校验, 成功后带回用户信息)
    LoginDialog login;
    if (login.exec() != QDialog::Accepted)
        return 0;

    // 3. 进入主窗口 (按登录角色装载功能模块)
    MainWindow mainWindow(login.user());
    mainWindow.showMaximized();
    return QApplication::exec();
}
