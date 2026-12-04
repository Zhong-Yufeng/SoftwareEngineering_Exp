#pragma once

#include <functional>
#include <string>

#include <QWidget>

class AppContext;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;
class QDoubleSpinBox;
class QDateEdit;

class BasePage : public QWidget
{
    public:
        BasePage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);

        virtual void Refresh() = 0;

        std::function<void()> SessionChanged;

    protected:
        void Warn(const QString& Message) const;
        void Info(const QString& Message) const;
        bool Ask(const QString& Message) const;
        QString UserName(const std::string& ID) const;

        AppContext* Ctx = nullptr;
        std::string Uid;
};

class DashboardPage : public BasePage
{
    public:
        DashboardPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        QLabel* Welcome = nullptr;
        QLabel* WelcomeSub = nullptr;
        QLabel* StatValue1 = nullptr;
        QLabel* StatValue2 = nullptr;
        QLabel* StatValue3 = nullptr;
        QLabel* StatValue4 = nullptr;
        QLabel* StatTitle1 = nullptr;
        QLabel* StatTitle2 = nullptr;
        QLabel* StatTitle3 = nullptr;
        QLabel* StatTitle4 = nullptr;
        QTableWidget* Recent = nullptr;
};

class BrowsePage : public BasePage
{
    public:
        BrowsePage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        QLineEdit* Keyword = nullptr;
        QComboBox* CategoryBox = nullptr;
        QComboBox* ConditionBox = nullptr;
        QComboBox* SortBox = nullptr;
        QTableWidget* Table = nullptr;
};

class ReservationsPage : public BasePage
{
    public:
        ReservationsPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        QTableWidget* Table = nullptr;
};

class TradesPage : public BasePage
{
    public:
        TradesPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        QTableWidget* Table = nullptr;
};

class SellerApplyPage : public BasePage
{
    public:
        SellerApplyPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        QWidget* Content = nullptr;
        class QVBoxLayout* ContentLayout = nullptr;
        QLineEdit* RealName = nullptr;
        QLabel* Status = nullptr;
        QLabel* Detail = nullptr;
        QPushButton* Submit = nullptr;
};

class ProfilePage : public BasePage
{
    public:
        ProfilePage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        QLineEdit* Nickname = nullptr;
        QLineEdit* QQ = nullptr;
        QLineEdit* Phone = nullptr;
        QLineEdit* StdNo = nullptr;
};

class PublishPage : public BasePage
{
    public:
        PublishPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        bool Submit(bool ForReview);
        QLineEdit* Title = nullptr;
        QPlainTextEdit* Description = nullptr;
        QComboBox* CategoryBox = nullptr;
        QDoubleSpinBox* Price = nullptr;
        QComboBox* ConditionBox = nullptr;
        QLineEdit* Location = nullptr;
        QLineEdit* Contact = nullptr;
};

class MyItemsPage : public BasePage
{
    public:
        MyItemsPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        void SubmitSelected();
        void ModifySelected();
        void OffShelfSelected();
        QTableWidget* Table = nullptr;
};

class SellerReservationsPage : public BasePage
{
    public:
        SellerReservationsPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        void RefreshTable();
        QComboBox* ItemBox = nullptr;
        QTableWidget* Table = nullptr;
};

class SellerTradesPage : public BasePage
{
    public:
        SellerTradesPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        QTableWidget* Table = nullptr;
};

class AdminApplicationsPage : public BasePage
{
    public:
        AdminApplicationsPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        QTableWidget* Table = nullptr;
};

class AdminItemsPage : public BasePage
{
    public:
        AdminItemsPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        QTableWidget* Table = nullptr;
};

class AdminUsersPage : public BasePage
{
    public:
        AdminUsersPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        QTableWidget* Table = nullptr;
};

class AdminLogsPage : public BasePage
{
    public:
        AdminLogsPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        QComboBox* TypeBox = nullptr;
        QLineEdit* Keyword = nullptr;
        QTableWidget* Table = nullptr;
};

class AdminStatsPage : public BasePage
{
    public:
        AdminStatsPage(AppContext* Context, std::string UserID, QWidget* Parent = nullptr);
        void Refresh() override;

    private:
        QDateEdit* From = nullptr;
        QDateEdit* To = nullptr;
        QLabel* Published = nullptr;
        QLabel* Reserved = nullptr;
        QLabel* Completed = nullptr;
};
