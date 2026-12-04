#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

#include "enums.h"

namespace Theme
{
    QString StyleSheet();

    QIcon MakeIcon(const QString& Glyph,
                   const QColor& Background,
                   const QColor& Foreground,
                   int Size = 22);

    QString Money(long long PriceCents);
    QString DateText(long long Ms);
    QString DateTimeText(long long Ms);

    QString CategoryText(Category Value);
    QString ConditionText(Condition Value);
    QString ItemStatusText(ItemStatus Value);
    QColor ItemStatusColor(ItemStatus Value);

    QString RoleText(Role Value);
    QString AccountStatusText(AccountStatus Value);
    QString ApplicationStatusText(ApplicationStatus Value);
    QColor ApplicationStatusColor(ApplicationStatus Value);

    QString ReservationStatusText(ReservationStatus Value);
    QString TradeStatusText(TradeStatus Value);
    QColor TradeStatusColor(TradeStatus Value);

    QString LogTypeText(LogType Value);

    QString Ellipsis(const QString& Text, int MaxLength);
}
