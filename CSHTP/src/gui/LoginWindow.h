#pragma once

#include <QWidget>

class AppContext;
class QLabel;
class QLineEdit;
class QStackedWidget;

class LoginWindow : public QWidget
{
    Q_OBJECT

    public:
        explicit LoginWindow(AppContext* Context, QWidget* Parent = nullptr);

    signals:
        void loggedIn();

    private:
        QWidget* BuildBrandPanel();
        QWidget* BuildLoginPage();
        QWidget* BuildRegisterPage();

        void DoLogin();
        void DoRegister();
        void ShowLoginPage();
        void ShowRegisterPage();

        AppContext* Ctx = nullptr;
        QStackedWidget* Stack = nullptr;

        QLineEdit* LoginAccount = nullptr;
        QLineEdit* LoginPassword = nullptr;
        QLabel* LoginError = nullptr;

        QLineEdit* RegisterPhone = nullptr;
        QLineEdit* RegisterStdNo = nullptr;
        QLineEdit* RegisterPassword = nullptr;
        QLineEdit* RegisterConfirm = nullptr;
        QLineEdit* RegisterNickname = nullptr;
        QLineEdit* RegisterQQ = nullptr;
        QLabel* RegisterError = nullptr;
};
