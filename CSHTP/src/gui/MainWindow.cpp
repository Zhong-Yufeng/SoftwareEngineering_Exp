#include "MainWindow.h"

#include "AppContext.h"
#include "Pages.h"
#include "Theme.h"

#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QSize>
#include <QStackedWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(AppContext* Context, QWidget* Parent)
    : QMainWindow(Parent), Ctx(Context)
{
    if (Ctx == nullptr || !Ctx->CurrentUser().has_value())
    {
        return;
    }
    Uid = QString::fromStdString(Ctx->CurrentUser()->UserID);

    setWindowTitle(QStringLiteral("CSHTP · 校园二手交易平台"));
    const QRect Available = QGuiApplication::primaryScreen()->availableGeometry();
    resize(qMin(1380, Available.width() - 40), qMin(880, Available.height() - 60));
    setMinimumSize(qMin(1000, Available.width() - 20), qMin(620, Available.height() - 40));
    setStyleSheet(Theme::StyleSheet());

    BuildUi();
    RefreshUserChrome();
    if (!Pages.empty())
    {
        SwitchTo(0);
    }
}

void MainWindow::BuildUi()
{
    auto* Central = new QWidget;
    Central->setObjectName(QStringLiteral("Root"));
    setCentralWidget(Central);

    auto* Layout = new QHBoxLayout(Central);
    Layout->setContentsMargins(0, 0, 0, 0);
    Layout->setSpacing(0);

    Sidebar = new QFrame;
    Sidebar->setObjectName(QStringLiteral("Sidebar"));
    Sidebar->setFixedWidth(252);
    auto* SidebarLayout = new QVBoxLayout(Sidebar);
    SidebarLayout->setContentsMargins(20, 26, 20, 20);
    SidebarLayout->setSpacing(14);
    BuildSidebar(SidebarLayout);
    Layout->addWidget(Sidebar);

    auto* Right = new QWidget;
    auto* RightLayout = new QVBoxLayout(Right);
    RightLayout->setContentsMargins(0, 0, 0, 0);
    RightLayout->setSpacing(0);

    auto* TopBar = new QFrame;
    TopBar->setObjectName(QStringLiteral("TopBar"));
    TopBar->setFixedHeight(82);
    auto* TopLayout = new QHBoxLayout(TopBar);
    TopLayout->setContentsMargins(28, 12, 26, 12);
    TopLayout->setSpacing(14);

    auto* Titles = new QVBoxLayout;
    Titles->setSpacing(3);
    PageTitle = new QLabel;
    PageTitle->setObjectName(QStringLiteral("H2"));
    PageSubtitle = new QLabel;
    PageSubtitle->setObjectName(QStringLiteral("Muted"));
    PageSubtitle->setWordWrap(true);
    Titles->addWidget(PageTitle);
    Titles->addWidget(PageSubtitle);
    TopLayout->addLayout(Titles, 1);

    auto* Mode = new QLabel(QStringLiteral("本地模式 · SQLite"));
    Mode->setObjectName(QStringLiteral("Pill"));
    TopLayout->addWidget(Mode);

    auto* RefreshButton = new QPushButton(QStringLiteral("刷新"));
    RefreshButton->setObjectName(QStringLiteral("Ghost"));
    RefreshButton->setCursor(Qt::PointingHandCursor);
    QObject::connect(RefreshButton, &QPushButton::clicked, this, &MainWindow::RefreshCurrent);
    TopLayout->addWidget(RefreshButton);

    RightLayout->addWidget(TopBar);

    Stack = new QStackedWidget;
    RightLayout->addWidget(Stack, 1);
    Layout->addWidget(Right, 1);

    BuildPages();
}

void MainWindow::BuildSidebar(QVBoxLayout* SidebarLayout)
{
    auto* Brand = new QHBoxLayout;
    Brand->setSpacing(12);

    auto* Mark = new QLabel(QStringLiteral("C"));
    Mark->setFixedSize(40, 40);
    Mark->setAlignment(Qt::AlignCenter);
    Mark->setStyleSheet(QStringLiteral(
        "background:#FFFFFF;color:#123E9E;border-radius:12px;"
        "font-size:21px;font-weight:800;"));
    Brand->addWidget(Mark);

    auto* BrandText = new QVBoxLayout;
    BrandText->setSpacing(0);
    auto* Name = new QLabel(QStringLiteral("CSHTP"));
    Name->setObjectName(QStringLiteral("BrandTitle"));
    Name->setStyleSheet(QStringLiteral("font-size:24px;"));
    auto* Sub = new QLabel(QStringLiteral("校园二手交易平台"));
    Sub->setObjectName(QStringLiteral("BrandSub"));
    BrandText->addWidget(Name);
    BrandText->addWidget(Sub);
    Brand->addLayout(BrandText, 1);
    SidebarLayout->addLayout(Brand);

    RolePill = new QLabel;
    RolePill->setObjectName(QStringLiteral("Pill"));
    RolePill->setAlignment(Qt::AlignCenter);
    SidebarLayout->addWidget(RolePill);

    NavItems = new QVBoxLayout;
    NavItems->setSpacing(5);
    SidebarLayout->addLayout(NavItems);
    SidebarLayout->addStretch();

    auto* UserBox = new QFrame;
    UserBox->setStyleSheet(QStringLiteral(
        "QFrame { background: rgba(255,255,255,0.10); border-radius: 12px; }"));
    auto* UserLayout = new QHBoxLayout(UserBox);
    UserLayout->setContentsMargins(12, 10, 12, 10);
    UserLayout->setSpacing(10);

    Avatar = new QLabel;
    Avatar->setObjectName(QStringLiteral("Avatar"));
    Avatar->setFixedSize(38, 38);
    Avatar->setAlignment(Qt::AlignCenter);
    UserLayout->addWidget(Avatar);

    auto* Text = new QVBoxLayout;
    Text->setSpacing(1);
    UserNameLabel = new QLabel;
    UserNameLabel->setStyleSheet(QStringLiteral("color:#FFFFFF;font-weight:700;"));
    UserRoleLabel = new QLabel;
    UserRoleLabel->setStyleSheet(QStringLiteral("color:#C7D8FF;font-size:12px;"));
    Text->addWidget(UserNameLabel);
    Text->addWidget(UserRoleLabel);
    UserLayout->addLayout(Text, 1);
    SidebarLayout->addWidget(UserBox);

    auto* Logout = new QPushButton(QStringLiteral("退出登录"));
    Logout->setObjectName(QStringLiteral("Logout"));
    Logout->setCursor(Qt::PointingHandCursor);
    QObject::connect(Logout, &QPushButton::clicked, this, &MainWindow::HandleLogout);
    SidebarLayout->addWidget(Logout);
}

void MainWindow::BuildPages()
{
    const User& Me = *Ctx->CurrentUser();
    const std::string Id = Uid.toStdString();

    AddPage(QStringLiteral("工作台"),
            QStringLiteral("概览"),
            QStringLiteral("⌂"),
            new DashboardPage(Ctx, Id));

    if (Me.UserRole == Role::Buyer)
    {
        AddPage(QStringLiteral("商品广场"), QStringLiteral("找好物"), QStringLiteral("▤"),
                new BrowsePage(Ctx, Id));
        AddPage(QStringLiteral("我的预约"), QStringLiteral("预约与取消"), QStringLiteral("◷"),
                new ReservationsPage(Ctx, Id));
        AddPage(QStringLiteral("我的交易"), QStringLiteral("购买记录"), QStringLiteral("⇄"),
                new TradesPage(Ctx, Id));
        AddPage(QStringLiteral("卖家认证"), QStringLiteral("申请成为卖家"), QStringLiteral("✓"),
                new SellerApplyPage(Ctx, Id));
        AddPage(QStringLiteral("个人资料"), QStringLiteral("昵称与联系方式"), QStringLiteral("◎"),
                new ProfilePage(Ctx, Id));
    }
    else if (Me.UserRole == Role::Seller)
    {
        AddPage(QStringLiteral("商品广场"), QStringLiteral("逛逛市场"), QStringLiteral("▤"),
                new BrowsePage(Ctx, Id));
        AddPage(QStringLiteral("发布商品"), QStringLiteral("创建新商品"), QStringLiteral("＋"),
                new PublishPage(Ctx, Id));
        AddPage(QStringLiteral("我的商品"), QStringLiteral("草稿、审核与下架"), QStringLiteral("▦"),
                new MyItemsPage(Ctx, Id));
        AddPage(QStringLiteral("预约管理"), QStringLiteral("确认买家预约"), QStringLiteral("☰"),
                new SellerReservationsPage(Ctx, Id));
        AddPage(QStringLiteral("交易管理"), QStringLiteral("完成线下交易"), QStringLiteral("⇄"),
                new SellerTradesPage(Ctx, Id));
        AddPage(QStringLiteral("个人资料"), QStringLiteral("昵称与联系方式"), QStringLiteral("◎"),
                new ProfilePage(Ctx, Id));
    }
    else
    {
        AddPage(QStringLiteral("卖家认证审核"), QStringLiteral("审核申请"), QStringLiteral("✓"),
                new AdminApplicationsPage(Ctx, Id));
        AddPage(QStringLiteral("商品审核"), QStringLiteral("发布审核与驳回"), QStringLiteral("⚑"),
                new AdminItemsPage(Ctx, Id));
        AddPage(QStringLiteral("用户管理"), QStringLiteral("封禁与违规处置"), QStringLiteral("♚"),
                new AdminUsersPage(Ctx, Id));
        AddPage(QStringLiteral("操作日志"), QStringLiteral("审计与追溯"), QStringLiteral("☷"),
                new AdminLogsPage(Ctx, Id));
        AddPage(QStringLiteral("平台统计"), QStringLiteral("发布、预约与交易"), QStringLiteral("◈"),
                new AdminStatsPage(Ctx, Id));
        AddPage(QStringLiteral("个人资料"), QStringLiteral("昵称与联系方式"), QStringLiteral("◎"),
                new ProfilePage(Ctx, Id));
    }
}

void MainWindow::AddPage(const QString& Title,
                         const QString& Subtitle,
                         const QString& Glyph,
                         BasePage* Page)
{
    Stack->addWidget(Page);
    const int Index = static_cast<int>(Pages.size());
    Pages.push_back({Title, Subtitle, Page});
    Page->SessionChanged = [this]() { RefreshUserChrome(); };

    auto* Button = new QPushButton(Title);
    Button->setObjectName(QStringLiteral("Nav"));
    Button->setCheckable(true);
    Button->setCursor(Qt::PointingHandCursor);
    Button->setIcon(Theme::MakeIcon(Glyph, QColor(255, 255, 255, 36), QColor("#FFFFFF"), 24));
    Button->setIconSize(QSize(22, 22));
    Button->setMinimumHeight(44);
    QObject::connect(Button, &QPushButton::clicked, this, [this, Index]() { SwitchTo(Index); });
    NavItems->addWidget(Button);
    NavButtons.push_back(Button);
}

void MainWindow::SwitchTo(int Index)
{
    if (Index < 0 || Index >= static_cast<int>(Pages.size()))
    {
        return;
    }
    Stack->setCurrentIndex(Index);
    for (int i = 0; i < static_cast<int>(NavButtons.size()); ++i)
    {
        NavButtons.at(i)->setChecked(i == Index);
    }
    PageTitle->setText(Pages.at(Index).Title);
    PageSubtitle->setText(Pages.at(Index).Subtitle);
    Pages.at(Index).Page->Refresh();
}

void MainWindow::RefreshCurrent()
{
    const int Index = Stack->currentIndex();
    if (Index >= 0 && Index < static_cast<int>(Pages.size()))
    {
        Pages.at(Index).Page->Refresh();
    }
}

void MainWindow::RefreshUserChrome()
{
    if (!Ctx->CurrentUser().has_value())
    {
        return;
    }
    const User& Me = *Ctx->CurrentUser();
    const QString Display = QString::fromStdString(Me.Nickname.empty() ? Me.UserPhone : Me.Nickname);
    UserNameLabel->setText(Display);
    UserRoleLabel->setText(QStringLiteral("%1 · %2").arg(
        Theme::RoleText(Me.UserRole), QString::fromStdString(Me.UserPhone)));
    Avatar->setText(Display.left(1).toUpper());
    RolePill->setText(QStringLiteral("%1工作台").arg(Theme::RoleText(Me.UserRole)));
}

void MainWindow::HandleLogout()
{
    const auto Answer = QMessageBox::question(this,
                                              QStringLiteral("退出登录"),
                                              QStringLiteral("确定退出当前账号吗？"),
                                              QMessageBox::Yes | QMessageBox::No,
                                              QMessageBox::No);
    if (Answer != QMessageBox::Yes)
    {
        return;
    }
    Ctx->ClearCurrentUser();
    emit logoutRequested();
    close();
}
