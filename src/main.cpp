#include <QApplication>
#include <QMessageBox>

#include "core/DatabaseManager.h"
#include "ui/login/LoginDialog.h"
#include "ui/main/MainWindow.h"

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

    // 2. 登录
    LoginDialog login;
    if (login.exec() != QDialog::Accepted)
        return 0;

    // 3. 进入主窗口
    MainWindow mainWindow(login.user());
    mainWindow.showMaximized();
    return QApplication::exec();
}
