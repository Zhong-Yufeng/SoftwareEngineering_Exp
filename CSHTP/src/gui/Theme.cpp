#include "Theme.h"

#include <QDateTime>
#include <QFont>
#include <QPainter>
#include <QPixmap>

namespace Theme
{
    QString StyleSheet()
    {
        return QStringLiteral(R"QSS(
* {
    font-family: "Microsoft YaHei UI", "Segoe UI", sans-serif;
    outline: none;
}
QWidget {
    color: #0F172A;
    font-size: 13px;
}
QMainWindow, QDialog, QWidget#Root {
    background: #F3F7FE;
}
QFrame#Sidebar {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 #08245C, stop:0.55 #123E9E, stop:1 #1D4ED8);
    border: none;
}
QFrame#TopBar {
    background: #FFFFFF;
    border-bottom: 1px solid #E3ECFA;
}
QFrame#Card {
    background: #FFFFFF;
    border: 1px solid #E0EAF8;
    border-radius: 14px;
}
QFrame#Hero {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
        stop:0 #0B3B8C, stop:1 #2563EB);
    border: none;
    border-radius: 18px;
}
QLabel#H1 {
    font-size: 27px;
    font-weight: 700;
    color: #0B1B3A;
}
QLabel#H2 {
    font-size: 18px;
    font-weight: 700;
    color: #0B1B3A;
}
QLabel#Muted {
    color: #64748B;
}
QLabel#Tiny {
    color: #7C8BA5;
    font-size: 12px;
}
QLabel#StatValue {
    font-size: 30px;
    font-weight: 800;
    color: #123E9E;
}
QLabel#BrandTitle {
    color: #FFFFFF;
    font-size: 30px;
    font-weight: 800;
    letter-spacing: 1px;
}
QLabel#BrandSub {
    color: #C7D8FF;
    font-size: 13px;
}
QLabel#Avatar {
    background: #EAF2FF;
    color: #1D4ED8;
    border-radius: 21px;
    font-size: 17px;
    font-weight: 700;
}
QLabel#Pill {
    background: #EAF2FF;
    color: #1D4ED8;
    border-radius: 9px;
    padding: 4px 10px;
    font-size: 12px;
    font-weight: 600;
}
QLabel#PillWarn {
    background: #FFF4E5;
    color: #B45309;
    border-radius: 9px;
    padding: 4px 10px;
    font-size: 12px;
    font-weight: 600;
}
QLabel#PillDanger {
    background: #FEF2F2;
    color: #DC2626;
    border-radius: 9px;
    padding: 4px 10px;
    font-size: 12px;
    font-weight: 600;
}
QLabel#PillOk {
    background: #ECFDF3;
    color: #047857;
    border-radius: 9px;
    padding: 4px 10px;
    font-size: 12px;
    font-weight: 600;
}
QLineEdit, QComboBox, QPlainTextEdit, QTextEdit, QSpinBox, QDoubleSpinBox, QDateEdit {
    background: #F8FBFF;
    border: 1px solid #D8E5F7;
    border-radius: 9px;
    padding: 8px 11px;
    selection-background-color: #2563EB;
    selection-color: #FFFFFF;
}
QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus,
QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus {
    background: #FFFFFF;
    border: 1px solid #2563EB;
}
QLineEdit:disabled, QComboBox:disabled {
    background: #F1F5FB;
    color: #94A3B8;
}
QComboBox::drop-down {
    border: none;
    width: 26px;
}
QComboBox QAbstractItemView {
    background: #FFFFFF;
    border: 1px solid #D8E5F7;
    border-radius: 8px;
    padding: 4px;
    selection-background-color: #EAF2FF;
    selection-color: #123E9E;
}
QPushButton {
    border-radius: 9px;
    padding: 8px 16px;
}
QPushButton#Primary {
    background: #2563EB;
    color: #FFFFFF;
    border: 1px solid #2563EB;
    font-weight: 700;
}
QPushButton#Primary:hover { background: #1D4ED8; border-color: #1D4ED8; }
QPushButton#Primary:pressed { background: #1E40AF; }
QPushButton#Primary:disabled { background: #A9C2F8; border-color: #A9C2F8; }
QPushButton#Ghost {
    background: #EFF6FF;
    color: #1D4ED8;
    border: 1px solid #D6E6FF;
    font-weight: 600;
}
QPushButton#Ghost:hover { background: #E0EDFF; }
QPushButton#Ghost:disabled { color: #A9B8D0; background: #F4F7FC; border-color: #E1E8F2; }
QPushButton#Danger {
    background: #FEF2F2;
    color: #DC2626;
    border: 1px solid #FECACA;
    font-weight: 600;
}
QPushButton#Danger:hover { background: #FEE2E2; }
QPushButton#Danger:disabled { color: #E7A5A5; background: #FFF7F7; border-color: #F6DADA; }
QPushButton#Link {
    background: transparent;
    color: #2563EB;
    border: none;
    padding: 4px 6px;
    text-align: left;
}
QPushButton#Link:hover { color: #1D4ED8; text-decoration: underline; }
QPushButton#Nav {
    background: transparent;
    color: #C7D8FF;
    border: none;
    border-radius: 10px;
    padding: 11px 13px;
    text-align: left;
    font-size: 14px;
}
QPushButton#Nav:hover { background: rgba(255,255,255,0.10); color: #FFFFFF; }
QPushButton#Nav:checked {
    background: #FFFFFF;
    color: #123E9E;
    font-weight: 700;
}
QPushButton#Logout {
    background: rgba(255,255,255,0.10);
    color: #E8F0FF;
    border: 1px solid rgba(255,255,255,0.18);
    font-weight: 600;
}
QPushButton#Logout:hover { background: rgba(255,255,255,0.18); }
QTableWidget {
    background: #FFFFFF;
    border: none;
    border-radius: 12px;
    gridline-color: transparent;
    alternate-background-color: #F8FBFF;
    selection-background-color: #EAF2FF;
    selection-color: #0F172A;
}
QTableWidget::item {
    padding: 8px 6px;
    border-bottom: 1px solid #EEF4FC;
}
QTableWidget::item:selected {
    background: #EAF2FF;
    color: #0F172A;
}
QHeaderView::section {
    background: #F4F8FF;
    color: #64748B;
    border: none;
    border-bottom: 1px solid #E5EEFA;
    padding: 10px 6px;
    font-weight: 700;
    font-size: 12px;
}
QTableCornerButton::section { background: #F4F8FF; border: none; }
QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 2px;
}
QScrollBar::handle:vertical {
    background: #C7D9F5;
    border-radius: 5px;
    min-height: 28px;
}
QScrollBar::handle:vertical:hover { background: #A9C4EF; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar:horizontal {
    background: transparent;
    height: 10px;
    margin: 2px;
}
QScrollBar::handle:horizontal {
    background: #C7D9F5;
    border-radius: 5px;
    min-width: 28px;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QTabWidget::pane { border: none; background: transparent; }
QTabBar::tab {
    background: transparent;
    color: #64748B;
    padding: 9px 16px;
    margin-right: 4px;
    border-radius: 8px;
    font-weight: 600;
}
QTabBar::tab:selected { background: #EAF2FF; color: #1D4ED8; }
QTabBar::tab:hover { color: #1D4ED8; }
QCheckBox { spacing: 7px; color: #475569; }
QMessageBox { background: #FFFFFF; }
QToolTip {
    background: #0F172A;
    color: #FFFFFF;
    border: none;
    padding: 6px 9px;
    border-radius: 6px;
}
)QSS");
    }

    QIcon MakeIcon(const QString& Glyph,
                   const QColor& Background,
                   const QColor& Foreground,
                   int Size)
    {
        QPixmap Pixmap(Size, Size);
        Pixmap.fill(Qt::transparent);

        QPainter Painter(&Pixmap);
        Painter.setRenderHint(QPainter::Antialiasing, true);
        Painter.setPen(Qt::NoPen);
        Painter.setBrush(Background);
        Painter.drawRoundedRect(QRectF(0, 0, Size, Size), Size * 0.30, Size * 0.30);

        QFont Font(QStringLiteral("Segoe UI Symbol"));
        Font.setPixelSize(static_cast<int>(Size * 0.52));
        Font.setBold(true);
        Painter.setFont(Font);
        Painter.setPen(Foreground);
        Painter.drawText(QRectF(0, 0, Size, Size), Qt::AlignCenter, Glyph);
        return QIcon(Pixmap);
    }

    QString Money(long long PriceCents)
    {
        return QStringLiteral("¥%1").arg(QString::number(PriceCents / 100.0, 'f', 2));
    }

    QString DateText(long long Ms)
    {
        if (Ms <= 0)
        {
            return QStringLiteral("—");
        }
        return QDateTime::fromMSecsSinceEpoch(Ms).toString(QStringLiteral("yyyy-MM-dd"));
    }

    QString DateTimeText(long long Ms)
    {
        if (Ms <= 0)
        {
            return QStringLiteral("—");
        }
        return QDateTime::fromMSecsSinceEpoch(Ms).toString(QStringLiteral("yyyy-MM-dd HH:mm"));
    }

    QString CategoryText(Category Value)
    {
        switch (Value)
        {
            case Category::Textbook: return QStringLiteral("教材");
            case Category::Digital: return QStringLiteral("数码");
            case Category::Clothing: return QStringLiteral("服饰");
            case Category::DailyGoods: return QStringLiteral("生活用品");
        }
        return QStringLiteral("其他");
    }

    QString ConditionText(Condition Value)
    {
        switch (Value)
        {
            case Condition::BrandNew: return QStringLiteral("全新");
            case Condition::LikeNew: return QStringLiteral("九成新");
            case Condition::Flawed: return QStringLiteral("有瑕疵");
        }
        return QStringLiteral("未知");
    }

    QString ItemStatusText(ItemStatus Value)
    {
        switch (Value)
        {
            case ItemStatus::Draft: return QStringLiteral("草稿");
            case ItemStatus::PendingReview: return QStringLiteral("待审核");
            case ItemStatus::Rejected: return QStringLiteral("已驳回");
            case ItemStatus::Published: return QStringLiteral("已发布");
            case ItemStatus::Confirmed: return QStringLiteral("交易中");
            case ItemStatus::OffShelf: return QStringLiteral("已下架");
            case ItemStatus::ViolationOffShelf: return QStringLiteral("违规下架");
            case ItemStatus::Traded: return QStringLiteral("交易完成");
        }
        return QStringLiteral("未知");
    }

    QColor ItemStatusColor(ItemStatus Value)
    {
        switch (Value)
        {
            case ItemStatus::Draft: return QColor("#64748B");
            case ItemStatus::PendingReview: return QColor("#B45309");
            case ItemStatus::Rejected: return QColor("#DC2626");
            case ItemStatus::Published: return QColor("#047857");
            case ItemStatus::Confirmed: return QColor("#1D4ED8");
            case ItemStatus::OffShelf: return QColor("#64748B");
            case ItemStatus::ViolationOffShelf: return QColor("#DC2626");
            case ItemStatus::Traded: return QColor("#047857");
        }
        return QColor("#64748B");
    }

    QString RoleText(Role Value)
    {
        switch (Value)
        {
            case Role::Buyer: return QStringLiteral("买家");
            case Role::Seller: return QStringLiteral("卖家");
            case Role::Admin: return QStringLiteral("管理员");
        }
        return QStringLiteral("用户");
    }

    QString AccountStatusText(AccountStatus Value)
    {
        return Value == AccountStatus::Banned ? QStringLiteral("已封禁") : QStringLiteral("正常");
    }

    QString ApplicationStatusText(ApplicationStatus Value)
    {
        switch (Value)
        {
            case ApplicationStatus::PendingReview: return QStringLiteral("待审核");
            case ApplicationStatus::Approved: return QStringLiteral("已通过");
            case ApplicationStatus::Rejected: return QStringLiteral("已驳回");
        }
        return QStringLiteral("未知");
    }

    QColor ApplicationStatusColor(ApplicationStatus Value)
    {
        switch (Value)
        {
            case ApplicationStatus::PendingReview: return QColor("#B45309");
            case ApplicationStatus::Approved: return QColor("#047857");
            case ApplicationStatus::Rejected: return QColor("#DC2626");
        }
        return QColor("#64748B");
    }

    QString ReservationStatusText(ReservationStatus Value)
    {
        return Value == ReservationStatus::Succeeded ? QStringLiteral("已成功") : QStringLiteral("待确认");
    }

    QString TradeStatusText(TradeStatus Value)
    {
        switch (Value)
        {
            case TradeStatus::InProgress: return QStringLiteral("进行中");
            case TradeStatus::Completed: return QStringLiteral("已完成");
            case TradeStatus::Cancelled: return QStringLiteral("已作废");
        }
        return QStringLiteral("未知");
    }

    QColor TradeStatusColor(TradeStatus Value)
    {
        switch (Value)
        {
            case TradeStatus::InProgress: return QColor("#1D4ED8");
            case TradeStatus::Completed: return QColor("#047857");
            case TradeStatus::Cancelled: return QColor("#DC2626");
        }
        return QColor("#64748B");
    }

    QString LogTypeText(LogType Value)
    {
        switch (Value)
        {
            case LogType::Register: return QStringLiteral("注册");
            case LogType::SubmitReview: return QStringLiteral("提交审核");
            case LogType::Audit: return QStringLiteral("审核");
            case LogType::OffShelf: return QStringLiteral("下架");
            case LogType::ViolationHandling: return QStringLiteral("违规处置");
            case LogType::Ban: return QStringLiteral("封禁");
            case LogType::Unban: return QStringLiteral("解封");
            case LogType::CreateReservation: return QStringLiteral("发起预约");
            case LogType::CancelReservation: return QStringLiteral("取消预约");
            case LogType::ConfirmReservation: return QStringLiteral("确认预约");
            case LogType::DeleteReservation: return QStringLiteral("删除预约");
            case LogType::CompleteTrade: return QStringLiteral("完成交易");
        }
        return QStringLiteral("未知");
    }

    QString Ellipsis(const QString& Text, int MaxLength)
    {
        if (Text.size() <= MaxLength)
        {
            return Text;
        }
        return Text.left(MaxLength) + QStringLiteral("…");
    }
}
