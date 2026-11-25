#include "Pages.h"

#include "AppContext.h"
#include "Theme.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <algorithm>
#include <string>
#include <vector>

namespace
{
    QString S(const std::string& Value)
    {
        return QString::fromStdString(Value);
    }

    QLabel* Label(const QString& Text, const char* ObjectName = nullptr)
    {
        auto* Result = new QLabel(Text);
        if (ObjectName != nullptr)
        {
            Result->setObjectName(QString::fromLatin1(ObjectName));
        }
        return Result;
    }

    QVBoxLayout* PageLayout(QWidget* Page)
    {
        auto* Scroll = new QScrollArea(Page);
        Scroll->setWidgetResizable(true);
        Scroll->setFrameShape(QFrame::NoFrame);
        Scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

        auto* Content = new QWidget;
        Content->setObjectName(QStringLiteral("PageContent"));
        auto* Root = new QVBoxLayout(Content);
        Root->setContentsMargins(28, 24, 28, 26);
        Root->setSpacing(18);
        Scroll->setWidget(Content);

        auto* Outer = new QVBoxLayout(Page);
        Outer->setContentsMargins(0, 0, 0, 0);
        Outer->addWidget(Scroll);
        return Root;
    }

    QFrame* Card(const QString& Title,
                 const QString& Subtitle,
                 QVBoxLayout** Body,
                 QWidget* Parent = nullptr)
    {
        auto* Frame = new QFrame(Parent);
        Frame->setObjectName(QStringLiteral("Card"));
        auto* Layout = new QVBoxLayout(Frame);
        Layout->setContentsMargins(20, 18, 20, 18);
        Layout->setSpacing(10);

        if (!Title.isEmpty())
        {
            Layout->addWidget(Label(Title, "H2"));
        }
        if (!Subtitle.isEmpty())
        {
            auto* Hint = Label(Subtitle, "Muted");
            Hint->setWordWrap(true);
            Layout->addWidget(Hint);
        }

        auto* Content = new QVBoxLayout;
        Content->setSpacing(12);
        Layout->addLayout(Content);
        if (Body != nullptr)
        {
            *Body = Content;
        }
        return Frame;
    }

    QFrame* StatCard(const QString& Title, QLabel** Value, QLabel** TitleOut = nullptr)
    {
        auto* Frame = new QFrame;
        Frame->setObjectName(QStringLiteral("Card"));
        auto* Layout = new QVBoxLayout(Frame);
        Layout->setContentsMargins(18, 16, 18, 16);
        Layout->setSpacing(6);
        auto* Caption = Label(Title, "Muted");
        Layout->addWidget(Caption);
        if (TitleOut != nullptr)
        {
            *TitleOut = Caption;
        }

        auto* Number = Label(QStringLiteral("0"), "StatValue");
        *Value = Number;
        Layout->addWidget(Number);
        return Frame;
    }

    QTableWidget* MakeTable(const QStringList& Headers)
    {
        auto* Table = new QTableWidget;
        Table->setColumnCount(Headers.size());
        Table->setHorizontalHeaderLabels(Headers);
        Table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        Table->setSelectionBehavior(QAbstractItemView::SelectRows);
        Table->setSelectionMode(QAbstractItemView::SingleSelection);
        Table->setAlternatingRowColors(true);
        Table->setShowGrid(false);
        Table->verticalHeader()->setVisible(false);
        Table->verticalHeader()->setDefaultSectionSize(44);
        Table->horizontalHeader()->setStretchLastSection(true);
        Table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        Table->setMinimumHeight(330);
        Table->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        return Table;
    }

    void AddRow(QTableWidget* Table,
                const QString& ID,
                const QStringList& Values,
                const QString& Aux = QString())
    {
        const int Row = Table->rowCount();
        Table->insertRow(Row);
        for (int Column = 0; Column < Values.size(); ++Column)
        {
            auto* Cell = new QTableWidgetItem(Values.at(Column));
            if (Column == 0)
            {
                Cell->setData(Qt::UserRole, ID);
                Cell->setData(Qt::UserRole + 1, Aux);
            }
            Table->setItem(Row, Column, Cell);
        }
    }

    void EmptyRow(QTableWidget* Table, const QString& Text)
    {
        Table->setRowCount(0);
        Table->insertRow(0);
        auto* Cell = new QTableWidgetItem(Text);
        Cell->setTextAlignment(Qt::AlignCenter);
        Cell->setForeground(QColor("#94A3B8"));
        Table->setItem(0, 0, Cell);
        Table->setSpan(0, 0, 1, std::max(1, Table->columnCount()));
    }

    QString SelectedID(QTableWidget* Table)
    {
        const int Row = Table->currentRow();
        if (Row < 0 || Table->item(Row, 0) == nullptr)
        {
            return QString();
        }
        return Table->item(Row, 0)->data(Qt::UserRole).toString();
    }

    QString SelectedAux(QTableWidget* Table)
    {
        const int Row = Table->currentRow();
        if (Row < 0 || Table->item(Row, 0) == nullptr)
        {
            return QString();
        }
        return Table->item(Row, 0)->data(Qt::UserRole + 1).toString();
    }

    QString UserName(AppContext* Ctx, const std::string& UserID)
    {
        const auto User = Ctx->Users.FindByID(UserID);
        if (!User.has_value())
        {
            return QStringLiteral("未知用户");
        }
        return S(User->Nickname.empty() ? User->UserPhone : User->Nickname);
    }

    QString ReasonOf(QWidget* Parent, const QString& Title)
    {
        bool Ok = false;
        const QString Reason = QInputDialog::getText(
            Parent, Title, QStringLiteral("请输入原因："), QLineEdit::Normal, QString(), &Ok);
        return Ok ? Reason.trimmed() : QString();
    }

    void ShowItemDetail(QWidget* Parent,
                        AppContext* Ctx,
                        const std::string& ItemID,
                        bool AllowReserve)
    {
        const auto Found = Ctx->Items.FindByID(ItemID);
        if (!Found.has_value())
        {
            QMessageBox::warning(Parent, QStringLiteral("提示"), QStringLiteral("商品不存在或已被删除。"));
            return;
        }
        const Item& Goods = *Found;

        QDialog Dialog(Parent);
        Dialog.setWindowTitle(QStringLiteral("商品详情"));
        Dialog.setMinimumWidth(560);
        auto* Layout = new QVBoxLayout(&Dialog);
        Layout->setContentsMargins(24, 22, 24, 18);
        Layout->setSpacing(14);

        Layout->addWidget(Label(S(Goods.Title), "H2"));
        auto* Status = new QLabel(Theme::ItemStatusText(Goods.Status));
        Status->setStyleSheet(QStringLiteral("color:%1;font-weight:700;").arg(
            Theme::ItemStatusColor(Goods.Status).name()));
        Layout->addWidget(Status);

        auto* Price = Label(Theme::Money(Goods.PriceCents), "StatValue");
        Layout->addWidget(Price);

        auto* Form = new QFormLayout;
        Form->setSpacing(10);
        Form->addRow(QStringLiteral("分类"), Label(Theme::CategoryText(Goods.ItemCategory)));
        Form->addRow(QStringLiteral("成色"), Label(Theme::ConditionText(Goods.ItemCondition)));
        Form->addRow(QStringLiteral("交易地点"), Label(S(Goods.TradeLocation)));
        Form->addRow(QStringLiteral("联系方式"), Label(S(Goods.Contact)));
        Form->addRow(QStringLiteral("卖家"), Label(UserName(Ctx, Goods.SellerID)));
        Form->addRow(QStringLiteral("发布时间"), Label(Theme::DateTimeText(Goods.PublishedAtMs)));
        Layout->addLayout(Form);

        if (Goods.RejectReason.has_value())
        {
            auto* Reason = Label(QStringLiteral("驳回原因：%1").arg(S(*Goods.RejectReason)), "Tiny");
            Reason->setWordWrap(true);
            Layout->addWidget(Reason);
        }

        auto* Description = Label(S(Goods.Description), "Muted");
        Description->setWordWrap(true);
        Layout->addWidget(Description);

        auto* Buttons = new QHBoxLayout;
        Buttons->addStretch();
        auto* Close = new QPushButton(QStringLiteral("关闭"));
        Close->setObjectName(QStringLiteral("Ghost"));
        QObject::connect(Close, &QPushButton::clicked, &Dialog, &QDialog::accept);
        Buttons->addWidget(Close);

        const bool IsBuyer = Ctx->CurrentUser().has_value() &&
                             Ctx->CurrentUser()->UserRole == Role::Buyer;
        if (AllowReserve && IsBuyer && Goods.Status == ItemStatus::Published)
        {
            auto* Reserve = new QPushButton(QStringLiteral("立即预约"));
            Reserve->setObjectName(QStringLiteral("Primary"));
            QObject::connect(Reserve, &QPushButton::clicked, &Dialog, [&]() {
                std::string Error;
                const auto Result = Ctx->Buyer.Reserve(Ctx->CurrentUser()->UserID, Goods.ItemID, &Error);
                if (!Result.has_value())
                {
                    QMessageBox::warning(&Dialog, QStringLiteral("预约失败"), S(Error));
                    return;
                }
                QMessageBox::information(&Dialog, QStringLiteral("预约成功"),
                                         QStringLiteral("已提交预约，等待卖家确认。"));
                Dialog.accept();
            });
            Buttons->addWidget(Reserve);
        }
        Layout->addLayout(Buttons);
        Dialog.exec();
    }

    bool EditItemDialog(QWidget* Parent, const Item& Goods, ItemInfo& Result)
    {
        QDialog Dialog(Parent);
        Dialog.setWindowTitle(QStringLiteral("修改商品"));
        Dialog.setMinimumWidth(520);
        auto* Layout = new QVBoxLayout(&Dialog);
        Layout->setContentsMargins(24, 22, 24, 18);
        Layout->setSpacing(12);

        auto* Title = new QLineEdit(S(Goods.Title));
        auto* Description = new QPlainTextEdit(S(Goods.Description));
        Description->setFixedHeight(110);
        auto* CategoryBox = new QComboBox;
        CategoryBox->addItem(QStringLiteral("教材"), static_cast<int>(Category::Textbook));
        CategoryBox->addItem(QStringLiteral("数码"), static_cast<int>(Category::Digital));
        CategoryBox->addItem(QStringLiteral("服饰"), static_cast<int>(Category::Clothing));
        CategoryBox->addItem(QStringLiteral("生活用品"), static_cast<int>(Category::DailyGoods));
        CategoryBox->setCurrentIndex(CategoryBox->findData(static_cast<int>(Goods.ItemCategory)));
        auto* Price = new QDoubleSpinBox;
        Price->setRange(0.01, 999999.0);
        Price->setDecimals(2);
        Price->setPrefix(QStringLiteral("¥ "));
        Price->setValue(Goods.PriceCents / 100.0);
        auto* ConditionBox = new QComboBox;
        ConditionBox->addItem(QStringLiteral("全新"), static_cast<int>(Condition::BrandNew));
        ConditionBox->addItem(QStringLiteral("九成新"), static_cast<int>(Condition::LikeNew));
        ConditionBox->addItem(QStringLiteral("有瑕疵"), static_cast<int>(Condition::Flawed));
        ConditionBox->setCurrentIndex(ConditionBox->findData(static_cast<int>(Goods.ItemCondition)));
        auto* Location = new QLineEdit(S(Goods.TradeLocation));
        auto* Contact = new QLineEdit(S(Goods.Contact));

        auto* Form = new QFormLayout;
        Form->setSpacing(10);
        Form->addRow(QStringLiteral("标题"), Title);
        Form->addRow(QStringLiteral("描述"), Description);
        Form->addRow(QStringLiteral("分类"), CategoryBox);
        Form->addRow(QStringLiteral("价格"), Price);
        Form->addRow(QStringLiteral("成色"), ConditionBox);
        Form->addRow(QStringLiteral("交易地点"), Location);
        Form->addRow(QStringLiteral("联系方式"), Contact);
        Layout->addLayout(Form);

        auto* Buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        Buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("保存"));
        Buttons->button(QDialogButtonBox::Ok)->setObjectName(QStringLiteral("Primary"));
        Buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
        Buttons->button(QDialogButtonBox::Cancel)->setObjectName(QStringLiteral("Ghost"));
        QObject::connect(Buttons, &QDialogButtonBox::accepted, &Dialog, &QDialog::accept);
        QObject::connect(Buttons, &QDialogButtonBox::rejected, &Dialog, &QDialog::reject);
        Layout->addWidget(Buttons);

        if (Dialog.exec() != QDialog::Accepted)
        {
            return false;
        }

        Result.Title = Title->text().trimmed().toStdString();
        Result.Description = Description->toPlainText().trimmed().toStdString();
        Result.ItemCategory = static_cast<Category>(CategoryBox->currentData().toInt());
        Result.PriceCents = static_cast<long long>(Price->value() * 100.0 + 0.5);
        Result.ItemCondition = static_cast<Condition>(ConditionBox->currentData().toInt());
        Result.TradeLocation = Location->text().trimmed().toStdString();
        Result.Contact = Contact->text().trimmed().toStdString();
        return true;
    }
}

BasePage::BasePage(AppContext* Context, std::string UserID, QWidget* Parent)
    : QWidget(Parent), Ctx(Context), Uid(std::move(UserID))
{
}

void BasePage::Warn(const QString& Message) const
{
    QMessageBox::warning(const_cast<BasePage*>(this), QStringLiteral("提示"), Message);
}

void BasePage::Info(const QString& Message) const
{
    QMessageBox::information(const_cast<BasePage*>(this), QStringLiteral("完成"), Message);
}

bool BasePage::Ask(const QString& Message) const
{
    return QMessageBox::question(const_cast<BasePage*>(this),
                                 QStringLiteral("请确认"),
                                 Message,
                                 QMessageBox::Yes | QMessageBox::No,
                                 QMessageBox::No) == QMessageBox::Yes;
}

QString BasePage::UserName(const std::string& ID) const
{
    return ::UserName(Ctx, ID);
}

// ============================================================================
// 工作台
// ============================================================================

DashboardPage::DashboardPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);

    auto* Hero = new QFrame;
    Hero->setObjectName(QStringLiteral("Hero"));
    auto* HeroLayout = new QHBoxLayout(Hero);
    HeroLayout->setContentsMargins(28, 26, 28, 26);
    auto* HeroText = new QVBoxLayout;
    Welcome = Label(QStringLiteral("欢迎回来"), "BrandTitle");
    WelcomeSub = Label(QString(), "BrandSub");
    WelcomeSub->setWordWrap(true);
    HeroText->addWidget(Welcome);
    HeroText->addWidget(WelcomeSub);
    HeroText->addStretch();
    HeroLayout->addLayout(HeroText, 1);

    auto* HeroBadge = new QLabel(QStringLiteral("CSHTP\n校园二手交易"));
    HeroBadge->setAlignment(Qt::AlignCenter);
    HeroBadge->setStyleSheet(QStringLiteral(
        "background: rgba(255,255,255,0.14); color:#FFFFFF; border-radius:16px;"
        "padding:18px 22px; font-size:13px; font-weight:600;"));
    HeroLayout->addWidget(HeroBadge);
    Root->addWidget(Hero);

    auto* Stats = new QHBoxLayout;
    Stats->setSpacing(14);
    Stats->addWidget(StatCard(QString(), &StatValue1, &StatTitle1));
    Stats->addWidget(StatCard(QString(), &StatValue2, &StatTitle2));
    Stats->addWidget(StatCard(QString(), &StatValue3, &StatTitle3));
    Stats->addWidget(StatCard(QString(), &StatValue4, &StatTitle4));
    Root->addLayout(Stats);

    QVBoxLayout* RecentBody = nullptr;
    auto* RecentCard = Card(QStringLiteral("最近动态"),
                            QStringLiteral("与你当前角色最相关的几条记录"),
                            &RecentBody);
    Recent = MakeTable({QStringLiteral("项目"), QStringLiteral("补充"),
                        QStringLiteral("价格 / 编号"), QStringLiteral("状态")});
    RecentBody->addWidget(Recent);
    Root->addWidget(RecentCard);
    Root->addStretch();

    Refresh();
}

void DashboardPage::Refresh()
{
    if (!Ctx->CurrentUser().has_value())
    {
        return;
    }
    const User& Me = *Ctx->CurrentUser();
    Welcome->setText(QStringLiteral("你好，%1").arg(
        S(Me.Nickname.empty() ? Me.UserPhone : Me.Nickname)));

    Recent->setRowCount(0);
    if (Me.UserRole == Role::Buyer)
    {
        WelcomeSub->setText(QStringLiteral("在校园里找到合适的二手好物，预约后等待卖家确认。"));
        StatTitle1->setText(QStringLiteral("待确认预约"));
        StatTitle2->setText(QStringLiteral("已成功预约"));
        StatTitle3->setText(QStringLiteral("我的交易"));
        StatTitle4->setText(QStringLiteral("在售商品"));
        const auto Reservations = Ctx->Buyer.ListMyReservations(Uid);
        std::size_t Pending = 0;
        std::size_t Succeeded = 0;
        for (const auto& R : Reservations)
        {
            if (R.Status == ReservationStatus::PendingConfirm)
            {
                ++Pending;
            }
            else
            {
                ++Succeeded;
            }
        }
        const auto Trades = Ctx->Buyer.ListMyTrades(Uid);
        ItemQuery Cond;
        Cond.Status = ItemStatus::Published;
        Cond.Sort = ItemSort::PublishedNewest;
        const auto Items = Ctx->Buyer.QueryItems(Cond, Uid);

        StatValue1->setText(QString::number(Pending));
        StatValue2->setText(QString::number(Succeeded));
        StatValue3->setText(QString::number(Trades.size()));
        StatValue4->setText(QString::number(Items.size()));

        Recent->setHorizontalHeaderLabels({QStringLiteral("商品"), QStringLiteral("分类"),
                                           QStringLiteral("价格"), QStringLiteral("状态")});
        for (std::size_t i = 0; i < Items.size() && i < 6; ++i)
        {
            const Item& It = Items.at(i);
            AddRow(Recent, S(It.ItemID),
                   {S(It.Title), Theme::CategoryText(It.ItemCategory),
                    Theme::Money(It.PriceCents), Theme::ItemStatusText(It.Status)});
        }
        if (Recent->rowCount() == 0)
        {
            EmptyRow(Recent, QStringLiteral("暂时没有已发布的商品"));
        }
    }
    else if (Me.UserRole == Role::Seller)
    {
        WelcomeSub->setText(QStringLiteral("管理你的商品、预约与交易，让每一次成交都清清楚楚。"));
        StatTitle1->setText(QStringLiteral("在售商品"));
        StatTitle2->setText(QStringLiteral("已完成交易"));
        StatTitle3->setText(QStringLiteral("待处理预约"));
        StatTitle4->setText(QStringLiteral("全部商品"));
        const auto Items = Ctx->Seller.ListMyItems(Uid);
        const auto Stats = Ctx->Seller.GetSellerStats(Uid);
        const auto Trades = Ctx->Seller.ListMyTrades(Uid);
        std::size_t PendingReservations = 0;
        for (const auto& It : Items)
        {
            const auto List = Ctx->Seller.ListItemReservations(Uid, It.ItemID);
            for (const auto& R : List)
            {
                if (R.Status == ReservationStatus::PendingConfirm)
                {
                    ++PendingReservations;
                }
            }
        }

        StatValue1->setText(QString::number(Stats.OnSaleCount));
        StatValue2->setText(QString::number(Stats.CompletedCount));
        StatValue3->setText(QString::number(PendingReservations));
        StatValue4->setText(QString::number(Items.size()));

        Recent->setHorizontalHeaderLabels({QStringLiteral("商品"), QStringLiteral("分类"),
                                           QStringLiteral("价格"), QStringLiteral("状态")});
        for (std::size_t i = 0; i < Items.size() && i < 6; ++i)
        {
            const Item& It = Items.at(i);
            AddRow(Recent, S(It.ItemID),
                   {S(It.Title), Theme::CategoryText(It.ItemCategory),
                    Theme::Money(It.PriceCents), Theme::ItemStatusText(It.Status)});
        }
        if (Recent->rowCount() == 0)
        {
            EmptyRow(Recent, QStringLiteral("还没有发布过商品"));
        }
    }
    else
    {
        WelcomeSub->setText(QStringLiteral("审核申请与商品、处置违规内容，维护平台秩序。"));
        StatTitle1->setText(QStringLiteral("待审核申请"));
        StatTitle2->setText(QStringLiteral("待审核商品"));
        StatTitle3->setText(QStringLiteral("平台用户"));
        StatTitle4->setText(QStringLiteral("操作日志"));
        const auto Applications = Ctx->Admin.ListApplications(ApplicationStatus::PendingReview);
        ItemQuery Cond;
        Cond.Status = ItemStatus::PendingReview;
        const auto Items = Ctx->Admin.QueryItems(Cond, Uid);
        std::string Error;
        const auto Users = Ctx->Admin.ListUsers(Uid, &Error);

        StatValue1->setText(QString::number(Applications.size()));
        StatValue2->setText(QString::number(Items.size()));
        StatValue3->setText(QString::number(Users.size()));
        StatValue4->setText(QString::number(Ctx->LogStore.Size()));

        Recent->setHorizontalHeaderLabels({QStringLiteral("待审核商品"), QStringLiteral("卖家"),
                                           QStringLiteral("价格"), QStringLiteral("状态")});
        for (std::size_t i = 0; i < Items.size() && i < 6; ++i)
        {
            const Item& It = Items.at(i);
            AddRow(Recent, S(It.ItemID),
                   {S(It.Title), UserName(It.SellerID),
                    Theme::Money(It.PriceCents), Theme::ItemStatusText(It.Status)});
        }
        if (Recent->rowCount() == 0)
        {
            EmptyRow(Recent, QStringLiteral("暂时没有待审核商品"));
        }
    }
}

// ============================================================================
// 商品广场
// ============================================================================

BrowsePage::BrowsePage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);

    QVBoxLayout* FilterBody = nullptr;
    auto* FilterCard = Card(QStringLiteral("筛选条件"), QString(), &FilterBody);
    auto* Row = new QHBoxLayout;
    Row->setSpacing(10);
    Keyword = new QLineEdit;
    Keyword->setPlaceholderText(QStringLiteral("搜索商品标题或描述"));
    CategoryBox = new QComboBox;
    CategoryBox->addItem(QStringLiteral("全部分类"), -1);
    CategoryBox->addItem(QStringLiteral("教材"), static_cast<int>(Category::Textbook));
    CategoryBox->addItem(QStringLiteral("数码"), static_cast<int>(Category::Digital));
    CategoryBox->addItem(QStringLiteral("服饰"), static_cast<int>(Category::Clothing));
    CategoryBox->addItem(QStringLiteral("生活用品"), static_cast<int>(Category::DailyGoods));
    ConditionBox = new QComboBox;
    ConditionBox->addItem(QStringLiteral("全部成色"), -1);
    ConditionBox->addItem(QStringLiteral("全新"), static_cast<int>(Condition::BrandNew));
    ConditionBox->addItem(QStringLiteral("九成新"), static_cast<int>(Condition::LikeNew));
    ConditionBox->addItem(QStringLiteral("有瑕疵"), static_cast<int>(Condition::Flawed));
    SortBox = new QComboBox;
    SortBox->addItem(QStringLiteral("最新发布"), static_cast<int>(ItemSort::PublishedNewest));
    SortBox->addItem(QStringLiteral("价格从低到高"), static_cast<int>(ItemSort::PriceAsc));
    SortBox->addItem(QStringLiteral("价格从高到低"), static_cast<int>(ItemSort::PriceDesc));

    Row->addWidget(Keyword, 2);
    Row->addWidget(CategoryBox);
    Row->addWidget(ConditionBox);
    Row->addWidget(SortBox);
    auto* Search = new QPushButton(QStringLiteral("搜索"));
    Search->setObjectName(QStringLiteral("Primary"));
    Row->addWidget(Search);
    auto* Reset = new QPushButton(QStringLiteral("重置"));
    Reset->setObjectName(QStringLiteral("Ghost"));
    Row->addWidget(Reset);
    FilterBody->addLayout(Row);
    Root->addWidget(FilterCard);

    QVBoxLayout* TableBody = nullptr;
    auto* TableCard = Card(QStringLiteral("在售商品"),
                           QStringLiteral("双击任意一行查看详情并预约"),
                           &TableBody);
    Table = MakeTable({QStringLiteral("编号"), QStringLiteral("商品"), QStringLiteral("分类"),
                       QStringLiteral("成色"), QStringLiteral("价格"), QStringLiteral("地点"),
                       QStringLiteral("状态")});
    TableBody->addWidget(Table);
    Root->addWidget(TableCard, 1);

    QObject::connect(Search, &QPushButton::clicked, this, &BrowsePage::Refresh);
    QObject::connect(Reset, &QPushButton::clicked, this, [this]() {
        Keyword->clear();
        CategoryBox->setCurrentIndex(0);
        ConditionBox->setCurrentIndex(0);
        SortBox->setCurrentIndex(0);
        Refresh();
    });
    QObject::connect(Keyword, &QLineEdit::returnPressed, this, &BrowsePage::Refresh);
    QObject::connect(Table, &QTableWidget::cellDoubleClicked, this,
                     [this](int, int) {
                         const QString ID = SelectedID(Table);
                         if (!ID.isEmpty())
                         {
                             ShowItemDetail(this, Ctx, ID.toStdString(), true);
                         }
                     });

    Refresh();
}

void BrowsePage::Refresh()
{
    ItemQuery Cond;
    const QString Word = Keyword->text().trimmed();
    if (!Word.isEmpty())
    {
        Cond.Keyword = Word.toStdString();
    }
    if (CategoryBox->currentData().toInt() >= 0)
    {
        Cond.ItemCategory = static_cast<Category>(CategoryBox->currentData().toInt());
    }
    if (ConditionBox->currentData().toInt() >= 0)
    {
        Cond.ItemCondition = static_cast<Condition>(ConditionBox->currentData().toInt());
    }
    Cond.Status = ItemStatus::Published;
    Cond.Sort = static_cast<ItemSort>(SortBox->currentData().toInt());

    const auto Items = Ctx->Buyer.QueryItems(Cond, Uid);
    Table->setRowCount(0);
    for (const auto& It : Items)
    {
        AddRow(Table, S(It.ItemID),
               {S(It.ItemID), S(It.Title), Theme::CategoryText(It.ItemCategory),
                Theme::ConditionText(It.ItemCondition), Theme::Money(It.PriceCents),
                S(It.TradeLocation), Theme::ItemStatusText(It.Status)});
    }
    if (Table->rowCount() == 0)
    {
        EmptyRow(Table, QStringLiteral("没有找到符合条件的商品"));
    }
}

// ============================================================================
// 我的预约
// ============================================================================

ReservationsPage::ReservationsPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);

    QVBoxLayout* Body = nullptr;
    auto* TableCard = Card(QStringLiteral("我的预约"),
                           QStringLiteral("预约后等待卖家确认；待确认的预约可以取消"),
                           &Body);
    auto* Bar = new QHBoxLayout;
    auto* Cancel = new QPushButton(QStringLiteral("取消预约"));
    Cancel->setObjectName(QStringLiteral("Danger"));
    auto* Detail = new QPushButton(QStringLiteral("查看商品"));
    Detail->setObjectName(QStringLiteral("Ghost"));
    auto* RefreshButton = new QPushButton(QStringLiteral("刷新"));
    RefreshButton->setObjectName(QStringLiteral("Ghost"));
    Bar->addWidget(Cancel);
    Bar->addWidget(Detail);
    Bar->addStretch();
    Bar->addWidget(RefreshButton);
    Body->addLayout(Bar);

    Table = MakeTable({QStringLiteral("预约号"), QStringLiteral("商品"), QStringLiteral("预约时间"),
                       QStringLiteral("状态"), QStringLiteral("确认时间")});
    Body->addWidget(Table);
    Root->addWidget(TableCard, 1);

    QObject::connect(RefreshButton, &QPushButton::clicked, this, &ReservationsPage::Refresh);
    QObject::connect(Detail, &QPushButton::clicked, this, [this]() {
        const QString ID = SelectedID(Table);
        if (ID.isEmpty())
        {
            Warn(QStringLiteral("请先选择一条预约。"));
            return;
        }
        std::string Error;
        const auto Found = Ctx->Buyer.FindMyReservation(Uid, ID.toStdString(), &Error);
        if (!Found.has_value())
        {
            Warn(S(Error));
            return;
        }
        ShowItemDetail(this, Ctx, Found->ItemID, false);
    });
    QObject::connect(Cancel, &QPushButton::clicked, this, [this]() {
        const QString ID = SelectedID(Table);
        if (ID.isEmpty())
        {
            Warn(QStringLiteral("请先选择一条预约。"));
            return;
        }
        if (!Ask(QStringLiteral("确定取消这条预约吗？")))
        {
            return;
        }
        std::string Error;
        const auto Found = Ctx->Buyer.FindMyReservation(Uid, ID.toStdString(), &Error);
        if (!Found.has_value())
        {
            Warn(S(Error));
            return;
        }
        if (!Ctx->Buyer.CancelReservation(Uid, Found->ItemID, ID.toStdString(), &Error))
        {
            Warn(S(Error));
            return;
        }
        Refresh();
    });

    Refresh();
}

void ReservationsPage::Refresh()
{
    const auto List = Ctx->Buyer.ListMyReservations(Uid);
    Table->setRowCount(0);
    for (const auto& R : List)
    {
        const auto It = Ctx->Items.FindByID(R.ItemID);
        const QString Title = It.has_value() ? S(It->Title) : QStringLiteral("商品已删除");
        AddRow(Table, S(R.ReservationID),
               {S(R.ReservationID), Title, Theme::DateTimeText(R.CreatedAtMs),
                Theme::ReservationStatusText(R.Status),
                R.ConfirmedAtMs.has_value() ? Theme::DateTimeText(*R.ConfirmedAtMs)
                                            : QStringLiteral("—")});
    }
    if (Table->rowCount() == 0)
    {
        EmptyRow(Table, QStringLiteral("还没有预约记录"));
    }
}

// ============================================================================
// 我的交易
// ============================================================================

TradesPage::TradesPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);
    QVBoxLayout* Body = nullptr;
    auto* TableCard = Card(QStringLiteral("我的交易"),
                           QStringLiteral("交易记录只增不删，商品下架后仍可追溯"),
                           &Body);
    Table = MakeTable({QStringLiteral("交易号"), QStringLiteral("商品"), QStringLiteral("卖家"),
                       QStringLiteral("价格"), QStringLiteral("状态"),
                       QStringLiteral("创建时间"), QStringLiteral("完成 / 作废")});
    Body->addWidget(Table);
    Root->addWidget(TableCard, 1);

    Refresh();
}

void TradesPage::Refresh()
{
    const auto List = Ctx->Buyer.ListMyTrades(Uid);
    Table->setRowCount(0);
    for (const auto& T : List)
    {
        const QString Time = T.CompletedAtMs > 0
            ? Theme::DateTimeText(T.CompletedAtMs)
            : (T.CancelledAtMs > 0 ? Theme::DateTimeText(T.CancelledAtMs) : QStringLiteral("—"));
        AddRow(Table, S(T.TradeID),
               {S(T.TradeID), S(T.ItemTitle), UserName(T.SellerID),
                Theme::Money(T.PriceCents), Theme::TradeStatusText(T.Status),
                Theme::DateTimeText(T.CreatedAtMs), Time});
    }
    if (Table->rowCount() == 0)
    {
        EmptyRow(Table, QStringLiteral("还没有交易记录"));
    }
}

// ============================================================================
// 卖家认证
// ============================================================================

SellerApplyPage::SellerApplyPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);
    QVBoxLayout* Body = nullptr;
    auto* CardFrame = Card(QStringLiteral("卖家认证"),
                           QStringLiteral("通过认证后即可发布商品、确认预约与完成交易"),
                           &Body);

    Status = Label(QStringLiteral("尚未提交申请"), "H2");
    Detail = Label(QString(), "Muted");
    Detail->setWordWrap(true);
    Body->addWidget(Status);
    Body->addWidget(Detail);

    auto* Form = new QFormLayout;
    Form->setSpacing(10);
    RealName = new QLineEdit;
    RealName->setPlaceholderText(QStringLiteral("请输入与校园身份一致的姓名"));
    Form->addRow(QStringLiteral("真实姓名"), RealName);
    Body->addLayout(Form);

    Submit = new QPushButton(QStringLiteral("提交认证申请"));
    Submit->setObjectName(QStringLiteral("Primary"));
    Body->addWidget(Submit, 0, Qt::AlignLeft);

    auto* Hint = Label(QStringLiteral("提交后由管理员审核；审核结果会显示在本页，通过后重新登录即可切换为卖家工作台。"), "Tiny");
    Hint->setWordWrap(true);
    Body->addWidget(Hint);

    Root->addWidget(CardFrame, 0, Qt::AlignTop);
    Root->addStretch();

    QObject::connect(Submit, &QPushButton::clicked, this, [this]() {
        const QString Name = RealName->text().trimmed();
        if (Name.isEmpty())
        {
            Warn(QStringLiteral("请填写真实姓名。"));
            return;
        }
        std::string Error;
        const auto Result = Ctx->Buyer.ApplyForSeller(Uid, Name.toStdString(), &Error);
        if (!Result.has_value())
        {
            Warn(S(Error));
            return;
        }
        Info(QStringLiteral("申请已提交，请等待管理员审核。"));
        Refresh();
    });

    Refresh();
}

void SellerApplyPage::Refresh()
{
    const auto Application = Ctx->Applications.FindByApplicant(Uid);
    if (!Application.has_value())
    {
        Status->setText(QStringLiteral("尚未提交申请"));
        Status->setStyleSheet(QString());
        Detail->setText(QStringLiteral("填写真实姓名后提交，管理员会尽快审核。"));
        RealName->setVisible(true);
        Submit->setVisible(true);
        return;
    }

    Status->setText(Theme::ApplicationStatusText(Application->AuditStatus));
    Status->setStyleSheet(QStringLiteral("color:%1;font-size:18px;font-weight:700;").arg(
        Theme::ApplicationStatusColor(Application->AuditStatus).name()));
    QString Text = QStringLiteral("真实姓名：%1\n提交时间：%2")
                       .arg(S(Application->RealName), Theme::DateTimeText(Application->SubmittedAtMs));
    if (Application->AuditedAtMs.has_value())
    {
        Text += QStringLiteral("\n审核时间：%1").arg(Theme::DateTimeText(*Application->AuditedAtMs));
    }
    if (Application->ReviewerID.has_value())
    {
        Text += QStringLiteral("\n审核人：%1").arg(UserName(*Application->ReviewerID));
    }
    if (Application->RejectReason.has_value())
    {
        Text += QStringLiteral("\n驳回原因：%1").arg(S(*Application->RejectReason));
    }
    Detail->setText(Text);
    RealName->setVisible(false);
    Submit->setVisible(false);
}

// ============================================================================
// 个人资料
// ============================================================================

ProfilePage::ProfilePage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);
    QVBoxLayout* Body = nullptr;
    auto* CardFrame = Card(QStringLiteral("个人资料"),
                           QStringLiteral("手机号与学号不可修改；昵称和 QQ 会展示给交易对方"),
                           &Body);

    auto* Form = new QFormLayout;
    Form->setSpacing(12);
    Phone = new QLineEdit;
    Phone->setEnabled(false);
    StdNo = new QLineEdit;
    StdNo->setEnabled(false);
    Nickname = new QLineEdit;
    QQ = new QLineEdit;
    Form->addRow(QStringLiteral("手机号"), Phone);
    Form->addRow(QStringLiteral("学号"), StdNo);
    Form->addRow(QStringLiteral("昵称"), Nickname);
    Form->addRow(QStringLiteral("QQ"), QQ);
    Body->addLayout(Form);

    auto* Save = new QPushButton(QStringLiteral("保存修改"));
    Save->setObjectName(QStringLiteral("Primary"));
    Body->addWidget(Save, 0, Qt::AlignLeft);
    Root->addWidget(CardFrame, 0, Qt::AlignTop);
    Root->addStretch();

    QObject::connect(Save, &QPushButton::clicked, this, [this]() {
        std::string Error;
        if (!Ctx->Buyer.UpdateProfile(Uid,
                                      Nickname->text().trimmed().toStdString(),
                                      QQ->text().trimmed().toStdString(),
                                      &Error))
        {
            Warn(S(Error));
            return;
        }
        Ctx->ReloadCurrentUser();
        if (SessionChanged)
        {
            SessionChanged();
        }
        Info(QStringLiteral("资料已更新。"));
    });

    Refresh();
}

void ProfilePage::Refresh()
{
    const auto User = Ctx->Users.FindByID(Uid);
    if (!User.has_value())
    {
        return;
    }
    Phone->setText(S(User->UserPhone));
    StdNo->setText(S(User->UserStdNo));
    Nickname->setText(S(User->Nickname));
    QQ->setText(S(User->QQNo));
}

// ============================================================================
// 发布商品
// ============================================================================

PublishPage::PublishPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);
    QVBoxLayout* Body = nullptr;
    auto* CardFrame = Card(QStringLiteral("发布商品"),
                           QStringLiteral("先保存草稿，再提交审核；审核通过后才会出现在商品广场"),
                           &Body);

    auto* Form = new QFormLayout;
    Form->setSpacing(12);
    Title = new QLineEdit;
    Title->setPlaceholderText(QStringLiteral("例如：高等数学（第七版）教材"));
    Description = new QPlainTextEdit;
    Description->setPlaceholderText(QStringLiteral("描述成色、使用情况、附件等"));
    Description->setFixedHeight(120);
    CategoryBox = new QComboBox;
    CategoryBox->addItem(QStringLiteral("教材"), static_cast<int>(Category::Textbook));
    CategoryBox->addItem(QStringLiteral("数码"), static_cast<int>(Category::Digital));
    CategoryBox->addItem(QStringLiteral("服饰"), static_cast<int>(Category::Clothing));
    CategoryBox->addItem(QStringLiteral("生活用品"), static_cast<int>(Category::DailyGoods));
    Price = new QDoubleSpinBox;
    Price->setRange(0.01, 999999.0);
    Price->setDecimals(2);
    Price->setPrefix(QStringLiteral("¥ "));
    Price->setValue(10.0);
    ConditionBox = new QComboBox;
    ConditionBox->addItem(QStringLiteral("全新"), static_cast<int>(Condition::BrandNew));
    ConditionBox->addItem(QStringLiteral("九成新"), static_cast<int>(Condition::LikeNew));
    ConditionBox->addItem(QStringLiteral("有瑕疵"), static_cast<int>(Condition::Flawed));
    Location = new QLineEdit;
    Location->setPlaceholderText(QStringLiteral("例如：东区食堂门口"));
    Contact = new QLineEdit;
    Contact->setPlaceholderText(QStringLiteral("QQ / 微信 / 手机号"));

    Form->addRow(QStringLiteral("标题"), Title);
    Form->addRow(QStringLiteral("描述"), Description);
    Form->addRow(QStringLiteral("分类"), CategoryBox);
    Form->addRow(QStringLiteral("价格"), Price);
    Form->addRow(QStringLiteral("成色"), ConditionBox);
    Form->addRow(QStringLiteral("交易地点"), Location);
    Form->addRow(QStringLiteral("联系方式"), Contact);
    Body->addLayout(Form);

    auto* Bar = new QHBoxLayout;
    auto* Draft = new QPushButton(QStringLiteral("保存草稿"));
    Draft->setObjectName(QStringLiteral("Ghost"));
    auto* Review = new QPushButton(QStringLiteral("提交审核"));
    Review->setObjectName(QStringLiteral("Primary"));
    Bar->addWidget(Draft);
    Bar->addWidget(Review);
    Bar->addStretch();
    Body->addLayout(Bar);
    Root->addWidget(CardFrame, 0, Qt::AlignTop);
    Root->addStretch();

    QObject::connect(Draft, &QPushButton::clicked, this, [this]() { Submit(false); });
    QObject::connect(Review, &QPushButton::clicked, this, [this]() { Submit(true); });
}

bool PublishPage::Submit(bool ForReview)
{
    if (Title->text().trimmed().isEmpty() || Description->toPlainText().trimmed().isEmpty() ||
        Location->text().trimmed().isEmpty() || Contact->text().trimmed().isEmpty())
    {
        Warn(QStringLiteral("标题、描述、交易地点和联系方式都不能为空。"));
        return false;
    }

    ItemInfo Data;
    Data.Title = Title->text().trimmed().toStdString();
    Data.Description = Description->toPlainText().trimmed().toStdString();
    Data.ItemCategory = static_cast<Category>(CategoryBox->currentData().toInt());
    Data.PriceCents = static_cast<long long>(Price->value() * 100.0 + 0.5);
    Data.ItemCondition = static_cast<Condition>(ConditionBox->currentData().toInt());
    Data.TradeLocation = Location->text().trimmed().toStdString();
    Data.Contact = Contact->text().trimmed().toStdString();

    std::string Error;
    const auto Draft = Ctx->Seller.CreateDraft(Uid, Data, &Error);
    if (!Draft.has_value())
    {
        Warn(S(Error));
        return false;
    }
    if (ForReview && !Ctx->Seller.SubmitForReview(Uid, Draft->ItemID, &Error))
    {
        Warn(S(Error));
        return false;
    }

    Info(ForReview ? QStringLiteral("已提交审核，请等待管理员处理。")
                   : QStringLiteral("草稿已保存，可在「我的商品」中提交审核。"));
    Title->clear();
    Description->clear();
    Location->clear();
    Contact->clear();
    return true;
}

void PublishPage::Refresh()
{
}

// ============================================================================
// 我的商品
// ============================================================================

MyItemsPage::MyItemsPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);
    QVBoxLayout* Body = nullptr;
    auto* TableCard = Card(QStringLiteral("我的商品"),
                           QStringLiteral("草稿和已驳回的商品可以修改后重新提交审核"),
                           &Body);
    auto* Bar = new QHBoxLayout;
    auto* Submit = new QPushButton(QStringLiteral("提交审核"));
    Submit->setObjectName(QStringLiteral("Primary"));
    auto* Modify = new QPushButton(QStringLiteral("修改"));
    Modify->setObjectName(QStringLiteral("Ghost"));
    auto* OffShelf = new QPushButton(QStringLiteral("下架"));
    OffShelf->setObjectName(QStringLiteral("Danger"));
    auto* RefreshButton = new QPushButton(QStringLiteral("刷新"));
    RefreshButton->setObjectName(QStringLiteral("Ghost"));
    Bar->addWidget(Submit);
    Bar->addWidget(Modify);
    Bar->addWidget(OffShelf);
    Bar->addStretch();
    Bar->addWidget(RefreshButton);
    Body->addLayout(Bar);

    Table = MakeTable({QStringLiteral("编号"), QStringLiteral("标题"), QStringLiteral("分类"),
                       QStringLiteral("价格"), QStringLiteral("状态"),
                       QStringLiteral("发布时间"), QStringLiteral("驳回原因")});
    Body->addWidget(Table);
    Root->addWidget(TableCard, 1);

    QObject::connect(RefreshButton, &QPushButton::clicked, this, &MyItemsPage::Refresh);
    QObject::connect(Submit, &QPushButton::clicked, this, &MyItemsPage::SubmitSelected);
    QObject::connect(Modify, &QPushButton::clicked, this, &MyItemsPage::ModifySelected);
    QObject::connect(OffShelf, &QPushButton::clicked, this, &MyItemsPage::OffShelfSelected);
    QObject::connect(Table, &QTableWidget::cellDoubleClicked, this,
                     [this](int, int) {
                         const QString ID = SelectedID(Table);
                         if (!ID.isEmpty())
                         {
                             ShowItemDetail(this, Ctx, ID.toStdString(), false);
                         }
                     });

    Refresh();
}

void MyItemsPage::Refresh()
{
    const auto Items = Ctx->Seller.ListMyItems(Uid);
    Table->setRowCount(0);
    for (const auto& It : Items)
    {
        AddRow(Table, S(It.ItemID),
               {S(It.ItemID), S(It.Title), Theme::CategoryText(It.ItemCategory),
                Theme::Money(It.PriceCents), Theme::ItemStatusText(It.Status),
                Theme::DateTimeText(It.PublishedAtMs),
                It.RejectReason.has_value() ? S(*It.RejectReason) : QStringLiteral("—")});
    }
    if (Table->rowCount() == 0)
    {
        EmptyRow(Table, QStringLiteral("还没有商品，去「发布商品」创建第一件吧"));
    }
}

void MyItemsPage::SubmitSelected()
{
    const QString ID = SelectedID(Table);
    if (ID.isEmpty())
    {
        Warn(QStringLiteral("请先选择一个商品。"));
        return;
    }
    std::string Error;
    const auto Found = Ctx->Seller.FindItem(Uid, ID.toStdString(), &Error);
    if (!Found.has_value())
    {
        Warn(S(Error));
        return;
    }
    if (Found->Status != ItemStatus::Draft && Found->Status != ItemStatus::Rejected)
    {
        Warn(QStringLiteral("只有草稿或已驳回的商品可以提交审核。"));
        return;
    }
    if (!Ctx->Seller.SubmitForReview(Uid, ID.toStdString(), &Error))
    {
        Warn(S(Error));
        return;
    }
    Info(QStringLiteral("已提交审核。"));
    Refresh();
}

void MyItemsPage::ModifySelected()
{
    const QString ID = SelectedID(Table);
    if (ID.isEmpty())
    {
        Warn(QStringLiteral("请先选择一个商品。"));
        return;
    }
    std::string Error;
    const auto Found = Ctx->Seller.FindItem(Uid, ID.toStdString(), &Error);
    if (!Found.has_value())
    {
        Warn(S(Error));
        return;
    }
    ItemInfo InfoValue;
    if (!EditItemDialog(this, *Found, InfoValue))
    {
        return;
    }
    if (!Ctx->Seller.ModifyItem(Uid, ID.toStdString(), InfoValue, &Error))
    {
        Warn(S(Error));
        return;
    }
    Info(QStringLiteral("商品已更新。"));
    Refresh();
}

void MyItemsPage::OffShelfSelected()
{
    const QString ID = SelectedID(Table);
    if (ID.isEmpty())
    {
        Warn(QStringLiteral("请先选择一个商品。"));
        return;
    }
    if (!Ask(QStringLiteral("下架后该商品的待确认预约会被删除，确定继续吗？")))
    {
        return;
    }
    std::string Error;
    if (!Ctx->Seller.OffShelfItem(Uid, ID.toStdString(), &Error))
    {
        Warn(S(Error));
        return;
    }
    Info(QStringLiteral("商品已下架。"));
    Refresh();
}

// ============================================================================
// 卖家预约管理
// ============================================================================

SellerReservationsPage::SellerReservationsPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);
    QVBoxLayout* Body = nullptr;
    auto* CardFrame = Card(QStringLiteral("预约管理"),
                           QStringLiteral("确认一条预约后，商品进入交易中，其余待确认预约会被删除"),
                           &Body);

    auto* Top = new QHBoxLayout;
    Top->addWidget(Label(QStringLiteral("选择商品")));
    ItemBox = new QComboBox;
    ItemBox->setMinimumWidth(280);
    Top->addWidget(ItemBox, 1);
    auto* RefreshButton = new QPushButton(QStringLiteral("刷新"));
    RefreshButton->setObjectName(QStringLiteral("Ghost"));
    Top->addWidget(RefreshButton);
    Body->addLayout(Top);

    Table = MakeTable({QStringLiteral("预约号"), QStringLiteral("买家"),
                       QStringLiteral("预约时间"), QStringLiteral("状态"),
                       QStringLiteral("确认时间")});
    Body->addWidget(Table);

    auto* Bar = new QHBoxLayout;
    auto* Confirm = new QPushButton(QStringLiteral("确认预约"));
    Confirm->setObjectName(QStringLiteral("Primary"));
    Bar->addWidget(Confirm);
    Bar->addStretch();
    Body->addLayout(Bar);
    Root->addWidget(CardFrame, 1);

    QObject::connect(RefreshButton, &QPushButton::clicked, this, &SellerReservationsPage::Refresh);
    QObject::connect(ItemBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
                     this, [this](int) { RefreshTable(); });
    QObject::connect(Confirm, &QPushButton::clicked, this, [this]() {
        if (ItemBox->currentData().toString().isEmpty())
        {
            Warn(QStringLiteral("请先选择商品。"));
            return;
        }
        const QString ReservationID = SelectedID(Table);
        if (ReservationID.isEmpty())
        {
            Warn(QStringLiteral("请先选择一条预约。"));
            return;
        }
        if (!Ask(QStringLiteral("确认这条预约后，其余待确认预约会被删除，确定继续吗？")))
        {
            return;
        }
        std::string Error;
        if (!Ctx->Seller.ConfirmReservation(Uid,
                                            ItemBox->currentData().toString().toStdString(),
                                            ReservationID.toStdString(),
                                            &Error))
        {
            Warn(S(Error));
            return;
        }
        Info(QStringLiteral("预约已确认，交易已创建。"));
        Refresh();
    });

    Refresh();
}

void SellerReservationsPage::Refresh()
{
    const QString Previous = ItemBox->currentData().toString();
    ItemBox->blockSignals(true);
    ItemBox->clear();
    const auto Items = Ctx->Seller.ListMyItems(Uid);
    for (const auto& It : Items)
    {
        if (It.Status == ItemStatus::Published || It.Status == ItemStatus::Confirmed)
        {
            ItemBox->addItem(QStringLiteral("%1 · %2").arg(S(It.Title), Theme::ItemStatusText(It.Status)),
                             S(It.ItemID));
        }
    }
    ItemBox->blockSignals(false);
    if (!Previous.isEmpty())
    {
        const int Index = ItemBox->findData(Previous);
        if (Index >= 0)
        {
            ItemBox->setCurrentIndex(Index);
        }
    }
    RefreshTable();
}

void SellerReservationsPage::RefreshTable()
{
    Table->setRowCount(0);
    const QString ItemID = ItemBox->currentData().toString();
    if (ItemID.isEmpty())
    {
        EmptyRow(Table, QStringLiteral("暂无可管理预约的商品"));
        return;
    }

    std::string Error;
    const auto List = Ctx->Seller.ListItemReservations(Uid, ItemID.toStdString(), &Error);
    if (!Error.empty())
    {
        EmptyRow(Table, S(Error));
        return;
    }
    for (const auto& R : List)
    {
        AddRow(Table, S(R.ReservationID),
               {S(R.ReservationID), UserName(R.BuyerID),
                Theme::DateTimeText(R.CreatedAtMs),
                Theme::ReservationStatusText(R.Status),
                R.ConfirmedAtMs.has_value() ? Theme::DateTimeText(*R.ConfirmedAtMs)
                                            : QStringLiteral("—")});
    }
    if (Table->rowCount() == 0)
    {
        EmptyRow(Table, QStringLiteral("该商品暂时没有预约"));
    }
}

// ============================================================================
// 卖家交易
// ============================================================================

SellerTradesPage::SellerTradesPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);
    QVBoxLayout* Body = nullptr;
    auto* TableCard = Card(QStringLiteral("交易管理"),
                           QStringLiteral("确认预约后交易进入「进行中」，线下交付后点击完成交易"),
                           &Body);
    auto* Bar = new QHBoxLayout;
    auto* Complete = new QPushButton(QStringLiteral("完成交易"));
    Complete->setObjectName(QStringLiteral("Primary"));
    auto* RefreshButton = new QPushButton(QStringLiteral("刷新"));
    RefreshButton->setObjectName(QStringLiteral("Ghost"));
    Bar->addWidget(Complete);
    Bar->addStretch();
    Bar->addWidget(RefreshButton);
    Body->addLayout(Bar);

    Table = MakeTable({QStringLiteral("交易号"), QStringLiteral("商品"), QStringLiteral("买家"),
                       QStringLiteral("价格"), QStringLiteral("状态"),
                       QStringLiteral("创建时间"), QStringLiteral("完成 / 作废")});
    Body->addWidget(Table);
    Root->addWidget(TableCard, 1);

    QObject::connect(RefreshButton, &QPushButton::clicked, this, &SellerTradesPage::Refresh);
    QObject::connect(Complete, &QPushButton::clicked, this, [this]() {
        const QString ItemID = SelectedAux(Table);
        if (ItemID.isEmpty())
        {
            Warn(QStringLiteral("请先选择一笔交易。"));
            return;
        }
        if (!Ask(QStringLiteral("确认线下交易已经完成吗？")))
        {
            return;
        }
        std::string Error;
        if (!Ctx->Seller.CompleteTrade(Uid, ItemID.toStdString(), &Error))
        {
            Warn(S(Error));
            return;
        }
        Info(QStringLiteral("交易已完成。"));
        Refresh();
    });

    Refresh();
}

void SellerTradesPage::Refresh()
{
    const auto List = Ctx->Seller.ListMyTrades(Uid);
    Table->setRowCount(0);
    for (const auto& T : List)
    {
        const QString Time = T.CompletedAtMs > 0
            ? Theme::DateTimeText(T.CompletedAtMs)
            : (T.CancelledAtMs > 0 ? Theme::DateTimeText(T.CancelledAtMs) : QStringLiteral("—"));
        AddRow(Table, S(T.TradeID),
               {S(T.TradeID), S(T.ItemTitle), UserName(T.BuyerID),
                Theme::Money(T.PriceCents), Theme::TradeStatusText(T.Status),
                Theme::DateTimeText(T.CreatedAtMs), Time},
               S(T.ItemID));
    }
    if (Table->rowCount() == 0)
    {
        EmptyRow(Table, QStringLiteral("还没有交易记录"));
    }
}

// ============================================================================
// 管理员：卖家认证审核
// ============================================================================

AdminApplicationsPage::AdminApplicationsPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);
    QVBoxLayout* Body = nullptr;
    auto* TableCard = Card(QStringLiteral("卖家认证审核"),
                           QStringLiteral("审核通过或驳回后立即生效"),
                           &Body);
    auto* Bar = new QHBoxLayout;
    auto* Approve = new QPushButton(QStringLiteral("通过"));
    Approve->setObjectName(QStringLiteral("Primary"));
    auto* Reject = new QPushButton(QStringLiteral("驳回"));
    Reject->setObjectName(QStringLiteral("Danger"));
    auto* RefreshButton = new QPushButton(QStringLiteral("刷新"));
    RefreshButton->setObjectName(QStringLiteral("Ghost"));
    Bar->addWidget(Approve);
    Bar->addWidget(Reject);
    Bar->addStretch();
    Bar->addWidget(RefreshButton);
    Body->addLayout(Bar);

    Table = MakeTable({QStringLiteral("申请号"), QStringLiteral("申请人"),
                       QStringLiteral("真实姓名"), QStringLiteral("状态"),
                       QStringLiteral("审核人"), QStringLiteral("提交时间"),
                       QStringLiteral("审核时间")});
    Body->addWidget(Table);
    Root->addWidget(TableCard, 1);

    QObject::connect(RefreshButton, &QPushButton::clicked, this, &AdminApplicationsPage::Refresh);
    QObject::connect(Approve, &QPushButton::clicked, this, [this]() {
        const QString ID = SelectedID(Table);
        if (ID.isEmpty())
        {
            Warn(QStringLiteral("请先选择一条申请。"));
            return;
        }
        std::string Error;
        if (!Ctx->Admin.ApproveApplication(Uid, ID.toStdString(), &Error))
        {
            Warn(S(Error));
            return;
        }
        Info(QStringLiteral("申请已通过，申请人已转为卖家。"));
        Refresh();
    });
    QObject::connect(Reject, &QPushButton::clicked, this, [this]() {
        const QString ID = SelectedID(Table);
        if (ID.isEmpty())
        {
            Warn(QStringLiteral("请先选择一条申请。"));
            return;
        }
        const QString Reason = ReasonOf(this, QStringLiteral("驳回卖家申请"));
        if (Reason.isEmpty())
        {
            return;
        }
        std::string Error;
        if (!Ctx->Admin.RejectApplication(Uid, ID.toStdString(), Reason.toStdString(), &Error))
        {
            Warn(S(Error));
            return;
        }
        Info(QStringLiteral("申请已驳回。"));
        Refresh();
    });
    Refresh();
}

void AdminApplicationsPage::Refresh()
{
    const auto List = Ctx->Admin.ListApplications();
    Table->setRowCount(0);
    for (const auto& A : List)
    {
        AddRow(Table, S(A.ApplicationID),
               {S(A.ApplicationID), UserName(A.ApplicantID), S(A.RealName),
                Theme::ApplicationStatusText(A.AuditStatus),
                A.ReviewerID.has_value() ? UserName(*A.ReviewerID) : QStringLiteral("—"),
                Theme::DateTimeText(A.SubmittedAtMs),
                A.AuditedAtMs.has_value() ? Theme::DateTimeText(*A.AuditedAtMs)
                                          : QStringLiteral("—")});
    }
    if (Table->rowCount() == 0)
    {
        EmptyRow(Table, QStringLiteral("暂时没有卖家认证申请"));
    }
}

// ============================================================================
// 管理员：商品审核
// ============================================================================

AdminItemsPage::AdminItemsPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);
    QVBoxLayout* Body = nullptr;
    auto* TableCard = Card(QStringLiteral("商品审核"),
                           QStringLiteral("审核通过或驳回后立即生效"),
                           &Body);
    auto* Bar = new QHBoxLayout;
    auto* Approve = new QPushButton(QStringLiteral("通过"));
    Approve->setObjectName(QStringLiteral("Primary"));
    auto* Reject = new QPushButton(QStringLiteral("驳回"));
    Reject->setObjectName(QStringLiteral("Danger"));
    auto* Detail = new QPushButton(QStringLiteral("查看"));
    Detail->setObjectName(QStringLiteral("Ghost"));
    auto* RefreshButton = new QPushButton(QStringLiteral("刷新"));
    RefreshButton->setObjectName(QStringLiteral("Ghost"));
    Bar->addWidget(Approve);
    Bar->addWidget(Reject);
    Bar->addWidget(Detail);
    Bar->addStretch();
    Bar->addWidget(RefreshButton);
    Body->addLayout(Bar);

    Table = MakeTable({QStringLiteral("编号"), QStringLiteral("商品"), QStringLiteral("卖家"),
                       QStringLiteral("价格"), QStringLiteral("状态"),
                       QStringLiteral("提交时间")});
    Body->addWidget(Table);
    Root->addWidget(TableCard, 1);

    QObject::connect(RefreshButton, &QPushButton::clicked, this, &AdminItemsPage::Refresh);
    QObject::connect(Approve, &QPushButton::clicked, this, [this]() {
        const QString ID = SelectedID(Table);
        if (ID.isEmpty())
        {
            Warn(QStringLiteral("请先选择一个商品。"));
            return;
        }
        std::string Error;
        if (!Ctx->Admin.ApproveItem(Uid, ID.toStdString(), &Error))
        {
            Warn(S(Error));
            return;
        }
        Info(QStringLiteral("商品已通过审核并发布。"));
        Refresh();
    });
    QObject::connect(Reject, &QPushButton::clicked, this, [this]() {
        const QString ID = SelectedID(Table);
        if (ID.isEmpty())
        {
            Warn(QStringLiteral("请先选择一个商品。"));
            return;
        }
        const QString Reason = ReasonOf(this, QStringLiteral("驳回商品"));
        if (Reason.isEmpty())
        {
            return;
        }
        std::string Error;
        if (!Ctx->Admin.RejectItem(Uid, ID.toStdString(), Reason.toStdString(), &Error))
        {
            Warn(S(Error));
            return;
        }
        Info(QStringLiteral("商品已驳回。"));
        Refresh();
    });
    QObject::connect(Detail, &QPushButton::clicked, this, [this]() {
        const QString ID = SelectedID(Table);
        if (!ID.isEmpty())
        {
            ShowItemDetail(this, Ctx, ID.toStdString(), false);
        }
    });
    QObject::connect(Table, &QTableWidget::cellDoubleClicked, this,
                     [this](int, int) {
                         const QString ID = SelectedID(Table);
                         if (!ID.isEmpty())
                         {
                             ShowItemDetail(this, Ctx, ID.toStdString(), false);
                         }
                     });

    Refresh();
}

void AdminItemsPage::Refresh()
{
    ItemQuery Cond;
    Cond.Status = ItemStatus::PendingReview;
    const auto Items = Ctx->Admin.QueryItems(Cond, Uid);
    Table->setRowCount(0);
    for (const auto& It : Items)
    {
        AddRow(Table, S(It.ItemID),
               {S(It.ItemID), S(It.Title), UserName(It.SellerID),
                Theme::Money(It.PriceCents), Theme::ItemStatusText(It.Status),
                Theme::DateTimeText(It.PublishedAtMs)});
    }
    if (Table->rowCount() == 0)
    {
        EmptyRow(Table, QStringLiteral("暂时没有待审核商品"));
    }
}

// ============================================================================
// 管理员：用户管理
// ============================================================================

AdminUsersPage::AdminUsersPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);
    QVBoxLayout* Body = nullptr;
    auto* TableCard = Card(QStringLiteral("用户管理"),
                           QStringLiteral("封禁会下架该用户的全部商品并删除相关预约；违规下架会通知卖家"),
                           &Body);
    auto* Bar = new QHBoxLayout;
    auto* Ban = new QPushButton(QStringLiteral("封禁"));
    Ban->setObjectName(QStringLiteral("Danger"));
    auto* Unban = new QPushButton(QStringLiteral("解封"));
    Unban->setObjectName(QStringLiteral("Ghost"));
    auto* Violation = new QPushButton(QStringLiteral("违规下架商品"));
    Violation->setObjectName(QStringLiteral("Danger"));
    auto* RefreshButton = new QPushButton(QStringLiteral("刷新"));
    RefreshButton->setObjectName(QStringLiteral("Ghost"));
    Bar->addWidget(Ban);
    Bar->addWidget(Unban);
    Bar->addWidget(Violation);
    Bar->addStretch();
    Bar->addWidget(RefreshButton);
    Body->addLayout(Bar);

    Table = MakeTable({QStringLiteral("用户"), QStringLiteral("手机号"), QStringLiteral("学号"),
                       QStringLiteral("角色"), QStringLiteral("状态"),
                       QStringLiteral("封禁原因")});
    Body->addWidget(Table);
    Root->addWidget(TableCard, 1);

    QObject::connect(RefreshButton, &QPushButton::clicked, this, &AdminUsersPage::Refresh);
    QObject::connect(Ban, &QPushButton::clicked, this, [this]() {
        const QString ID = SelectedID(Table);
        if (ID.isEmpty())
        {
            Warn(QStringLiteral("请先选择一个用户。"));
            return;
        }
        const QString Reason = ReasonOf(this, QStringLiteral("封禁用户"));
        if (Reason.isEmpty())
        {
            return;
        }
        std::string Error;
        if (!Ctx->Admin.BanUser(Uid, ID.toStdString(), Reason.toStdString(), &Error))
        {
            Warn(S(Error));
            return;
        }
        Info(QStringLiteral("用户已封禁。"));
        Refresh();
    });
    QObject::connect(Unban, &QPushButton::clicked, this, [this]() {
        const QString ID = SelectedID(Table);
        if (ID.isEmpty())
        {
            Warn(QStringLiteral("请先选择一个用户。"));
            return;
        }
        std::string Error;
        if (!Ctx->Admin.UnbanUser(Uid, ID.toStdString(), &Error))
        {
            Warn(S(Error));
            return;
        }
        Info(QStringLiteral("用户已解封。"));
        Refresh();
    });
    QObject::connect(Violation, &QPushButton::clicked, this, [this]() {
        bool Ok = false;
        const QString ItemID = QInputDialog::getText(this, QStringLiteral("违规下架商品"),
                                                     QStringLiteral("商品编号："),
                                                     QLineEdit::Normal, QString(), &Ok)
                                   .trimmed();
        if (!Ok || ItemID.isEmpty())
        {
            return;
        }
        const QString Reason = ReasonOf(this, QStringLiteral("违规下架原因"));
        if (Reason.isEmpty())
        {
            return;
        }
        std::string Error;
        if (!Ctx->Admin.ViolationOffShelfItem(Uid, ItemID.toStdString(), Reason.toStdString(), &Error))
        {
            Warn(S(Error));
            return;
        }
        Info(QStringLiteral("商品已违规下架。"));
        Refresh();
    });

    Refresh();
}

void AdminUsersPage::Refresh()
{
    std::string Error;
    const auto Users = Ctx->Admin.ListUsers(Uid, &Error);
    Table->setRowCount(0);
    if (!Error.empty())
    {
        EmptyRow(Table, S(Error));
        return;
    }
    for (const auto& U : Users)
    {
        AddRow(Table, S(U.UserID),
               {UserName(U.UserID), S(U.UserPhone), S(U.UserStdNo),
                Theme::RoleText(U.UserRole), Theme::AccountStatusText(U.Status),
                U.Reason.has_value() ? S(*U.Reason) : QStringLiteral("—")});
    }
    if (Table->rowCount() == 0)
    {
        EmptyRow(Table, QStringLiteral("暂无用户"));
    }
}

// ============================================================================
// 管理员：操作日志
// ============================================================================

AdminLogsPage::AdminLogsPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);
    QVBoxLayout* Body = nullptr;
    auto* TableCard = Card(QStringLiteral("操作日志"),
                           QStringLiteral("日志只增不删，用于追溯平台上的关键操作"),
                           &Body);
    auto* Bar = new QHBoxLayout;
    TypeBox = new QComboBox;
    TypeBox->addItem(QStringLiteral("全部类型"), -1);
    for (int Type = 0; Type <= static_cast<int>(LogType::CompleteTrade); ++Type)
    {
        TypeBox->addItem(Theme::LogTypeText(static_cast<LogType>(Type)), Type);
    }
    Keyword = new QLineEdit;
    Keyword->setPlaceholderText(QStringLiteral("搜索操作人、对象编号或描述"));
    auto* Query = new QPushButton(QStringLiteral("查询"));
    Query->setObjectName(QStringLiteral("Primary"));
    auto* RefreshButton = new QPushButton(QStringLiteral("刷新"));
    RefreshButton->setObjectName(QStringLiteral("Ghost"));
    Bar->addWidget(TypeBox);
    Bar->addWidget(Keyword, 1);
    Bar->addWidget(Query);
    Bar->addWidget(RefreshButton);
    Body->addLayout(Bar);

    Table = MakeTable({QStringLiteral("时间"), QStringLiteral("类型"), QStringLiteral("操作人"),
                       QStringLiteral("对象类型"), QStringLiteral("对象编号"),
                       QStringLiteral("描述")});
    Body->addWidget(Table);
    Root->addWidget(TableCard, 1);

    QObject::connect(Query, &QPushButton::clicked, this, &AdminLogsPage::Refresh);
    QObject::connect(RefreshButton, &QPushButton::clicked, this, &AdminLogsPage::Refresh);
    QObject::connect(Keyword, &QLineEdit::returnPressed, this, &AdminLogsPage::Refresh);

    Refresh();
}

void AdminLogsPage::Refresh()
{
    LogQuery Cond;
    if (TypeBox->currentData().toInt() >= 0)
    {
        Cond.Type = static_cast<LogType>(TypeBox->currentData().toInt());
    }
    Cond.Keyword = Keyword->text().trimmed().toStdString();

    std::vector<OperationLog> Logs;
    std::string Error;
    if (!Ctx->Admin.QueryLogs(Uid, Cond, &Logs, &Error))
    {
        Warn(S(Error));
        return;
    }
    Table->setRowCount(0);
    for (const auto& Log : Logs)
    {
        AddRow(Table, S(Log.LogID),
               {Theme::DateTimeText(Log.OperatedAtMs), Theme::LogTypeText(Log.Type),
                UserName(Log.OperatorID), S(Log.ObjectType), S(Log.ObjectID),
                S(Log.Description)});
    }
    if (Table->rowCount() == 0)
    {
        EmptyRow(Table, QStringLiteral("没有符合条件的日志"));
    }
}

// ============================================================================
// 管理员：平台统计
// ============================================================================

AdminStatsPage::AdminStatsPage(AppContext* Context, std::string UserID, QWidget* Parent)
    : BasePage(Context, std::move(UserID), Parent)
{
    auto* Root = PageLayout(this);
    QVBoxLayout* Body = nullptr;
    auto* FilterCard = Card(QStringLiteral("统计时间窗"),
                            QStringLiteral("默认统计最近 30 天，可调整日期后重新统计"),
                            &Body);
    auto* Bar = new QHBoxLayout;
    From = new QDateEdit(QDate::currentDate().addDays(-30));
    From->setCalendarPopup(true);
    From->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    To = new QDateEdit(QDate::currentDate());
    To->setCalendarPopup(true);
    To->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    auto* Query = new QPushButton(QStringLiteral("统计"));
    Query->setObjectName(QStringLiteral("Primary"));
    Bar->addWidget(Label(QStringLiteral("从")));
    Bar->addWidget(From);
    Bar->addWidget(Label(QStringLiteral("到")));
    Bar->addWidget(To);
    Bar->addWidget(Query);
    Bar->addStretch();
    Body->addLayout(Bar);
    Root->addWidget(FilterCard);

    auto* Stats = new QHBoxLayout;
    Stats->setSpacing(14);
    Stats->addWidget(StatCard(QStringLiteral("发布量"), &Published));
    Stats->addWidget(StatCard(QStringLiteral("预约量"), &Reserved));
    Stats->addWidget(StatCard(QStringLiteral("完成交易量"), &Completed));
    Root->addLayout(Stats);
    Root->addStretch();

    QObject::connect(Query, &QPushButton::clicked, this, &AdminStatsPage::Refresh);
    Refresh();
}

void AdminStatsPage::Refresh()
{
    const long long FromMs = QDateTime(From->date(), QTime(0, 0)).toMSecsSinceEpoch();
    const long long ToMs = QDateTime(To->date(), QTime(23, 59, 59, 999)).toMSecsSinceEpoch();
    const PlatformStats Stats = Ctx->Admin.GetPlatformStats(FromMs, ToMs);
    Published->setText(QString::number(Stats.PublishedCount));
    Reserved->setText(QString::number(Stats.ReservationCount));
    Completed->setText(QString::number(Stats.CompletedTradeCount));
}
