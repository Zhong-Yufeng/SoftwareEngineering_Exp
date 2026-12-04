#include <QApplication>
#include <QDir>
#include <QFont>
#include <QMessageBox>

#include "AppContext.h"
#include "LoginWindow.h"
#include "MainWindow.h"
#include "Theme.h"

int main(int Argc, char* Argv[])
{
    QApplication App(Argc, Argv);
    App.setApplicationName(QStringLiteral("CSHTP"));
    App.setOrganizationName(QStringLiteral("CSHTP"));
    App.setStyleSheet(Theme::StyleSheet());

    QFont UiFont(QStringLiteral("Microsoft YaHei UI"));
    UiFont.setPointSize(10);
    App.setFont(UiFont);

    const QString DataDir = QDir(App.applicationDirPath()).filePath(QStringLiteral("data"));
    QDir().mkpath(DataDir);
    const QString DbPath = QDir(DataDir).filePath(QStringLiteral("cshtp.db"));

    AppContext Ctx;
    if (!Ctx.Open(DbPath.toStdString()))
    {
        QMessageBox::critical(nullptr,
                              QStringLiteral("数据库打开失败"),
                              QString::fromStdString(Ctx.LastError.empty() ? "无法打开 cshtp.db" : Ctx.LastError));
        return 1;
    }

    if (!Ctx.SeedDemoData())
    {
        QMessageBox::warning(nullptr,
                             QStringLiteral("演示数据"),
                             QString::fromStdString(Ctx.LastError.empty() ? "演示数据初始化失败" : Ctx.LastError));
    }

    LoginWindow Login(&Ctx);
    MainWindow* Main = nullptr;

    QObject::connect(&Login, &LoginWindow::loggedIn, &Login, [&]()
    {
        Login.hide();
        Main = new MainWindow(&Ctx);
        Main->setAttribute(Qt::WA_DeleteOnClose);

        QObject::connect(Main, &MainWindow::logoutRequested, &Login, [&]()
        {
            Main = nullptr;
            Login.show();
            Login.raise();
            Login.activateWindow();
        });
        Main->show();
    });

    Login.show();
    return App.exec();
}
