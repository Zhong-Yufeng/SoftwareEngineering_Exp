#include "LoginWindow.h"

#include "AppContext.h"
#include "Theme.h"

#include <QCheckBox>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace
{
    class BrandPanel : public QWidget
    {
        public:
            explicit BrandPanel(QWidget* Parent = nullptr) : QWidget(Parent)
            {
                setFixedWidth(470);
                setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
            }

        protected:
            void paintEvent(QPaintEvent*) override
            {
                QPainter Painter(this);
                Painter.setRenderHint(QPainter::Antialiasing, true);

                QLinearGradient Gradient(0, 0, width(), height());
                Gradient.setColorAt(0.0, QColor("#071E4F"));
                Gradient.setColorAt(0.45, QColor("#0E3A9C"));
                Gradient.setColorAt(1.0, QColor("#2563EB"));
                Painter.fillRect(rect(), Gradient);

                Painter.setPen(Qt::NoPen);
                Painter.setBrush(QColor(255, 255, 255, 18));
                Painter.drawEllipse(QPointF(width() * 0.92, height() * 0.08), 220, 220);
                Painter.setBrush(QColor(255, 255, 255, 12));
                Painter.drawEllipse(QPointF(width() * 0.10, height() * 0.72), 260, 260);
                Painter.setBrush(QColor(125, 180, 255, 24));
                Painter.drawEllipse(QPointF(width() * 0.82, height() * 0.78), 150, 150);

                Painter.setPen(QPen(QColor(255, 255, 255, 20), 1));
                for (int X = 40; X < width(); X += 46)
                {
                    Painter.drawLine(X, 0, X + 160, height());
                }
            }
    };

    QLabel* FieldLabel(const QString& Text)
    {
        auto* Label = new QLabel(Text);
        Label->setStyleSheet(QStringLiteral("color:#475569;font-size:12px;font-weight:600;"));
        return Label;
    }

    QLabel* ErrorLabel()
    {
        auto* Label = new QLabel;
        Label->setWordWrap(true);
        Label->setStyleSheet(QStringLiteral("color:#DC2626;font-size:12px;"));
        Label->hide();
        return Label;
    }
}

LoginWindow::LoginWindow(AppContext* Context, QWidget* Parent)
    : QWidget(Parent), Ctx(Context)
{
    setWindowTitle(QStringLiteral("CSHTP 校园二手交易平台"));
    setObjectName(QStringLiteral("Root"));
    resize(1180, 760);
    setMinimumSize(1100, 700);

    auto* RootLayout = new QHBoxLayout(this);
    RootLayout->setContentsMargins(0, 0, 0, 0);
    RootLayout->setSpacing(0);

    RootLayout->addWidget(BuildBrandPanel(), 0);

    auto* Right = new QWidget;
    Right->setStyleSheet(QStringLiteral("background:#FFFFFF;"));
    auto* RightLayout = new QVBoxLayout(Right);
    RightLayout->setContentsMargins(58, 46, 58, 38);
    RightLayout->setSpacing(0);

    Stack = new QStackedWidget;
    Stack->addWidget(BuildLoginPage());
    Stack->addWidget(BuildRegisterPage());
    RightLayout->addWidget(Stack);
    RootLayout->addWidget(Right, 1);

    setWindowIcon(Theme::MakeIcon(QStringLiteral("◆"), QColor("#2563EB"), QColor("#FFFFFF"), 32));
}

QWidget* LoginWindow::BuildBrandPanel()
{
    auto* Panel = new BrandPanel;
    auto* Layout = new QVBoxLayout(Panel);
    Layout->setContentsMargins(54, 56, 54, 46);
    Layout->setSpacing(0);

    auto* Tag = new QLabel(QStringLiteral("CAMPUS  ·  SECOND-HAND"));
    Tag->setStyleSheet(QStringLiteral(
        "color:#D6E6FF;background:rgba(255,255,255,0.12);border:1px solid rgba(255,255,255,0.18);"
        "border-radius:10px;padding:6px 12px;font-size:11px;font-weight:700;letter-spacing:1px;"));
    Tag->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    Layout->addWidget(Tag, 0, Qt::AlignLeft);
    Layout->addSpacing(38);

    auto* Title = new QLabel(QStringLiteral("CSHTP"));
    Title->setObjectName(QStringLiteral("BrandTitle"));
    Layout->addWidget(Title);

    auto* SubTitle = new QLabel(QStringLiteral("校园二手交易平台"));
    SubTitle->setObjectName(QStringLiteral("BrandSub"));
    SubTitle->setStyleSheet(QStringLiteral("color:#D6E6FF;font-size:18px;font-weight:600;"));
    Layout->addWidget(SubTitle);
    Layout->addSpacing(14);

    auto* Intro = new QLabel(QStringLiteral(
        "把闲置交给需要的人。\n"
        "一个账号，覆盖买家、卖家与管理员三种角色。"));
    Intro->setWordWrap(true);
    Intro->setStyleSheet(QStringLiteral("color:#B9CFF5;font-size:14px;line-height:1.9;"));
    Layout->addWidget(Intro);
    Layout->addStretch(1);

    const auto Feature = [&](const QString& Glyph, const QString& TitleText, const QString& Desc)
    {
        auto* Row = new QHBoxLayout;
        Row->setSpacing(13);

        auto* Icon = new QLabel;
        Icon->setPixmap(Theme::MakeIcon(Glyph, QColor(255, 255, 255, 28), QColor("#FFFFFF"), 38)
                            .pixmap(38, 38));
        Icon->setFixedSize(38, 38);
        Row->addWidget(Icon, 0, Qt::AlignTop);

        auto* TextLayout = new QVBoxLayout;
        TextLayout->setSpacing(2);
        auto* Name = new QLabel(TitleText);
        Name->setStyleSheet(QStringLiteral("color:#FFFFFF;font-size:14px;font-weight:700;"));
        auto* Detail = new QLabel(Desc);
        Detail->setStyleSheet(QStringLiteral("color:#AFC7F0;font-size:12px;"));
        TextLayout->addWidget(Name);
        TextLayout->addWidget(Detail);
        Row->addLayout(TextLayout, 1);

        Layout->addLayout(Row);
        Layout->addSpacing(16);
    };

    Feature(QStringLiteral("✓"), QStringLiteral("可信认证"), QStringLiteral("管理员审核卖家资质与商品"));
    Feature(QStringLiteral("◷"), QStringLiteral("一键预约"), QStringLiteral("买家发起预约，卖家确认成交"));
    Feature(QStringLiteral("▤"), QStringLiteral("全程留痕"), QStringLiteral("审核、封禁、交易与日志可追溯"));
    Layout->addStretch(1);

    auto* Footer = new QLabel(QStringLiteral("2026  ·  软件工程课程项目"));
    Footer->setStyleSheet(QStringLiteral("color:#8FACDD;font-size:11px;"));
    Layout->addWidget(Footer);

    return Panel;
}

QWidget* LoginWindow::BuildLoginPage()
{
    auto* Page = new QWidget;
    auto* Layout = new QVBoxLayout(Page);
    Layout->setContentsMargins(0, 14, 0, 8);
    Layout->setSpacing(0);

    auto* Title = new QLabel(QStringLiteral("欢迎回来"));
    Title->setObjectName(QStringLiteral("H1"));
    Layout->addWidget(Title);

    auto* Sub = new QLabel(QStringLiteral("登录后继续浏览、预约或管理你的交易。"));
    Sub->setObjectName(QStringLiteral("Muted"));
    Sub->setStyleSheet(QStringLiteral("color:#64748B;font-size:13px;"));
    Layout->addWidget(Sub);
    Layout->addSpacing(26);

    auto* Card = new QFrame;
    Card->setObjectName(QStringLiteral("Card"));
    auto* Shadow = new QGraphicsDropShadowEffect(Card);
    Shadow->setBlurRadius(34);
    Shadow->setOffset(0, 12);
    Shadow->setColor(QColor(15, 23, 42, 28));
    Card->setGraphicsEffect(Shadow);

    auto* Form = new QVBoxLayout(Card);
    Form->setContentsMargins(30, 28, 30, 26);
    Form->setSpacing(9);

    Form->addWidget(FieldLabel(QStringLiteral("账号（手机号 / 管理员工号）")));
    LoginAccount = new QLineEdit;
    LoginAccount->setPlaceholderText(QStringLiteral("请输入账号"));
    LoginAccount->setMinimumHeight(42);
    Form->addWidget(LoginAccount);
    Form->addSpacing(7);

    Form->addWidget(FieldLabel(QStringLiteral("密码")));
    LoginPassword = new QLineEdit;
    LoginPassword->setPlaceholderText(QStringLiteral("请输入密码"));
    LoginPassword->setEchoMode(QLineEdit::Password);
    LoginPassword->setMinimumHeight(42);
    Form->addWidget(LoginPassword);

    auto* ShowPassword = new QCheckBox(QStringLiteral("显示密码"));
    ShowPassword->setStyleSheet(QStringLiteral("color:#64748B;font-size:12px;"));
    Form->addWidget(ShowPassword);
    connect(ShowPassword, &QCheckBox::toggled, this, [this](bool Checked)
    {
        LoginPassword->setEchoMode(Checked ? QLineEdit::Normal : QLineEdit::Password);
    });

    LoginError = ErrorLabel();
    Form->addWidget(LoginError);

    auto* LoginButton = new QPushButton(QStringLiteral("登 录"));
    LoginButton->setObjectName(QStringLiteral("Primary"));
    LoginButton->setMinimumHeight(46);
    LoginButton->setCursor(Qt::PointingHandCursor);
    LoginButton->setStyleSheet(QStringLiteral(
        "QPushButton { background:#2563EB; color:#FFFFFF; border:1px solid #2563EB;"
        "border-radius:9px; font-weight:700; font-size:14px; }"
        "QPushButton:hover { background:#1D4ED8; border-color:#1D4ED8; }"
        "QPushButton:pressed { background:#1E40AF; }"));
    Form->addWidget(LoginButton);
    connect(LoginButton, &QPushButton::clicked, this, &LoginWindow::DoLogin);
    connect(LoginPassword, &QLineEdit::returnPressed, this, &LoginWindow::DoLogin);
    connect(LoginAccount, &QLineEdit::returnPressed, this, &LoginWindow::DoLogin);

    Form->addSpacing(16);
    auto* Demo = new QFrame;
    Demo->setStyleSheet(QStringLiteral(
        "background:#F1F6FF;border:1px solid #E0EBFB;border-radius:10px;"));
    auto* DemoLayout = new QVBoxLayout(Demo);
    DemoLayout->setContentsMargins(14, 11, 14, 11);
    DemoLayout->setSpacing(4);
    auto* DemoTitle = new QLabel(QStringLiteral("演示账号"));
    DemoTitle->setStyleSheet(QStringLiteral("color:#1D4ED8;font-size:12px;font-weight:700;"));
    DemoLayout->addWidget(DemoTitle);
    auto* DemoText = new QLabel(QStringLiteral(
        "管理员  admin / admin123\n"
        "卖家  13800000001 / 123456\n"
        "卖家  13800000002 / 123456\n"
        "买家  13800000003 / 123456"));
    DemoText->setStyleSheet(QStringLiteral("color:#64748B;font-size:12px;line-height:1.7;"));
    DemoLayout->addWidget(DemoText);
    Form->addWidget(Demo);

    Layout->addWidget(Card);

    auto* Bottom = new QHBoxLayout;
    Bottom->setContentsMargins(2, 18, 2, 0);
    auto* Hint = new QLabel(QStringLiteral("还没有买家账号？"));
    Hint->setStyleSheet(QStringLiteral("color:#94A3B8;font-size:12px;"));
    auto* RegisterLink = new QPushButton(QStringLiteral("立即注册"));
    RegisterLink->setObjectName(QStringLiteral("Link"));
    RegisterLink->setCursor(Qt::PointingHandCursor);
    Bottom->addWidget(Hint);
    Bottom->addWidget(RegisterLink);
    Bottom->addStretch(1);
    Layout->addLayout(Bottom);
    connect(RegisterLink, &QPushButton::clicked, this, &LoginWindow::ShowRegisterPage);

    return Page;
}

QWidget* LoginWindow::BuildRegisterPage()
{
    auto* Page = new QWidget;
    auto* Layout = new QVBoxLayout(Page);
    Layout->setContentsMargins(0, 4, 0, 4);
    Layout->setSpacing(0);

    auto* Back = new QPushButton(QStringLiteral("←  返回登录"));
    Back->setObjectName(QStringLiteral("Link"));
    Back->setCursor(Qt::PointingHandCursor);
    Back->setMaximumWidth(110);
    Layout->addWidget(Back, 0, Qt::AlignLeft);
    connect(Back, &QPushButton::clicked, this, &LoginWindow::ShowLoginPage);

    Layout->addSpacing(10);
    auto* Title = new QLabel(QStringLiteral("创建买家账号"));
    Title->setObjectName(QStringLiteral("H1"));
    Layout->addWidget(Title);
    auto* Sub = new QLabel(QStringLiteral("注册后可申请成为卖家，管理员账号由平台发放。"));
    Sub->setStyleSheet(QStringLiteral("color:#64748B;font-size:13px;"));
    Layout->addWidget(Sub);
    Layout->addSpacing(20);

    auto* Card = new QFrame;
    Card->setObjectName(QStringLiteral("Card"));
    auto* Form = new QVBoxLayout(Card);
    Form->setContentsMargins(28, 24, 28, 22);
    Form->setSpacing(7);

    const auto AddField = [&](const QString& LabelText, QLineEdit*& Edit, const QString& Placeholder,
                              bool Password = false)
    {
        Form->addWidget(FieldLabel(LabelText));
        Edit = new QLineEdit;
        Edit->setPlaceholderText(Placeholder);
        Edit->setMinimumHeight(40);
        if (Password)
        {
            Edit->setEchoMode(QLineEdit::Password);
        }
        Form->addWidget(Edit);
        Form->addSpacing(3);
    };

    auto* Grid = new QGridLayout;
    Grid->setHorizontalSpacing(14);
    Grid->setVerticalSpacing(4);

    const auto AddGridField = [&](int Row, int Col, const QString& LabelText, QLineEdit*& Edit,
                                  const QString& Placeholder, bool Password = false)
    {
        auto* Box = new QVBoxLayout;
        Box->setSpacing(6);
        Box->addWidget(FieldLabel(LabelText));
        Edit = new QLineEdit;
        Edit->setPlaceholderText(Placeholder);
        Edit->setMinimumHeight(40);
        if (Password)
        {
            Edit->setEchoMode(QLineEdit::Password);
        }
        Box->addWidget(Edit);
        Grid->addLayout(Box, Row, Col);
    };

    AddGridField(0, 0, QStringLiteral("手机号"), RegisterPhone, QStringLiteral("登录账号"));
    AddGridField(0, 1, QStringLiteral("学号"), RegisterStdNo, QStringLiteral("校内学号"));
    AddGridField(1, 0, QStringLiteral("密码"), RegisterPassword, QStringLiteral("至少 6 位"), true);
    AddGridField(1, 1, QStringLiteral("确认密码"), RegisterConfirm, QStringLiteral("再次输入"), true);
    AddGridField(2, 0, QStringLiteral("昵称"), RegisterNickname, QStringLiteral("展示名称"));
    AddGridField(2, 1, QStringLiteral("QQ 号"), RegisterQQ, QStringLiteral("联系方式"));
    Form->addLayout(Grid);

    RegisterError = ErrorLabel();
    Form->addWidget(RegisterError);
    Form->addSpacing(6);

    auto* RegisterButton = new QPushButton(QStringLiteral("完成注册"));
    RegisterButton->setObjectName(QStringLiteral("Primary"));
    RegisterButton->setMinimumHeight(44);
    RegisterButton->setCursor(Qt::PointingHandCursor);
    RegisterButton->setStyleSheet(QStringLiteral(
        "QPushButton { background:#2563EB; color:#FFFFFF; border:1px solid #2563EB;"
        "border-radius:9px; font-weight:700; font-size:14px; }"
        "QPushButton:hover { background:#1D4ED8; border-color:#1D4ED8; }"
        "QPushButton:pressed { background:#1E40AF; }"));
    Form->addWidget(RegisterButton);
    connect(RegisterButton, &QPushButton::clicked, this, &LoginWindow::DoRegister);
    connect(RegisterConfirm, &QLineEdit::returnPressed, this, &LoginWindow::DoRegister);

    Layout->addWidget(Card);
    Layout->addStretch(1);
    return Page;
}

void LoginWindow::ShowLoginPage()
{
    Stack->setCurrentIndex(0);
    LoginError->hide();
}

void LoginWindow::ShowRegisterPage()
{
    Stack->setCurrentIndex(1);
    RegisterError->hide();
}

void LoginWindow::DoLogin()
{
    LoginError->hide();
    const QString Account = LoginAccount->text().trimmed();
    const QString Password = LoginPassword->text();
    if (Account.isEmpty() || Password.isEmpty())
    {
        LoginError->setText(QStringLiteral("请输入账号和密码。"));
        LoginError->show();
        return;
    }

    std::string Error;
    const auto UserValue = Ctx->Login.Login(Account.toStdString(), Password.toStdString(), &Error);
    if (!UserValue.has_value())
    {
        LoginError->setText(QString::fromStdString(Error.empty() ? "账号或密码错误" : Error));
        LoginError->show();
        return;
    }

    Ctx->SetCurrentUser(UserValue.value());
    emit loggedIn();
}

void LoginWindow::DoRegister()
{
    RegisterError->hide();
    const QString Phone = RegisterPhone->text().trimmed();
    const QString StdNo = RegisterStdNo->text().trimmed();
    const QString Password = RegisterPassword->text();
    const QString Confirm = RegisterConfirm->text();
    const QString Nickname = RegisterNickname->text().trimmed();
    const QString QQ = RegisterQQ->text().trimmed();

    if (Phone.isEmpty() || StdNo.isEmpty() || Password.isEmpty() || Nickname.isEmpty())
    {
        RegisterError->setText(QStringLiteral("手机号、学号、密码、昵称为必填项。"));
        RegisterError->show();
        return;
    }
    if (Password != Confirm)
    {
        RegisterError->setText(QStringLiteral("两次输入的密码不一致。"));
        RegisterError->show();
        return;
    }

    std::string Error;
    const auto UserValue = Ctx->Buyer.Register(Phone.toStdString(),
                                               StdNo.toStdString(),
                                               Password.toStdString(),
                                               Nickname.toStdString(),
                                               QQ.toStdString(),
                                               &Error);
    if (!UserValue.has_value())
    {
        RegisterError->setText(QString::fromStdString(Error.empty() ? "注册失败" : Error));
        RegisterError->show();
        return;
    }

    QMessageBox::information(this, QStringLiteral("注册成功"),
                             QStringLiteral("账号已创建，请使用手机号登录。"));
    LoginAccount->setText(Phone);
    LoginPassword->clear();
    RegisterPassword->clear();
    RegisterConfirm->clear();
    ShowLoginPage();
}
