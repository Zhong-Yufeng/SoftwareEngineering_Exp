#pragma once

#include <QMainWindow>
#include <QString>

#include <vector>

class AppContext;
class BasePage;
class QFrame;
class QLabel;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;

class MainWindow : public QMainWindow
{
    Q_OBJECT

    public:
        explicit MainWindow(AppContext* Context, QWidget* Parent = nullptr);

    signals:
        void logoutRequested();

    private:
        struct NavEntry
        {
            QString Title;
            QString Subtitle;
            BasePage* Page = nullptr;
        };

        void BuildUi();
        void BuildSidebar(QVBoxLayout* SidebarLayout);
        void BuildPages();
        void AddPage(const QString& Title,
                     const QString& Subtitle,
                     const QString& Glyph,
                     BasePage* Page);
        void SwitchTo(int Index);
        void RefreshCurrent();
        void RefreshUserChrome();
        void HandleLogout();

        AppContext* Ctx = nullptr;
        QString Uid;

        QFrame* Sidebar = nullptr;
        QVBoxLayout* NavItems = nullptr;
        QStackedWidget* Stack = nullptr;
        QLabel* PageTitle = nullptr;
        QLabel* PageSubtitle = nullptr;
        QLabel* Avatar = nullptr;
        QLabel* UserNameLabel = nullptr;
        QLabel* UserRoleLabel = nullptr;
        QLabel* RolePill = nullptr;

        std::vector<NavEntry> Pages;
        std::vector<QPushButton*> NavButtons;
};
