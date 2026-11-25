#pragma once

#include <optional>
#include <string>

#include "User.h"
#include "LoginService.h"
#include "BuyerService.h"
#include "SellerService.h"
#include "AdminService.h"

#include "SqliteDatabase.h"
#include "SqliteUserStore.h"
#include "SqliteItemStore.h"
#include "SqliteReservationStore.h"
#include "SqliteTradeRecordStore.h"
#include "SqliteSellerApplicationStore.h"
#include "SqliteAuditRecordStore.h"
#include "SqliteOperationLogStore.h"

// GUI 与 CLI 共用同一套服务层；这里只负责把一个独立连接上的
// store / service 组合起来，并保存当前登录用户。
class AppContext
{
    public:
        AppContext() = default;

        bool Open(const std::string& DbPath);
        bool SeedDemoData();

        const std::optional<User>& CurrentUser() const { return UserSession; }
        std::optional<User> ReloadCurrentUser();
        void SetCurrentUser(const User& UserValue) { UserSession = UserValue; }
        void ClearCurrentUser() { UserSession.reset(); }

        std::string LastError;

        // 数据库连接必须比所有 store / service 先构造、后析构
        SqliteDatabase Db;
        SqliteUserStore Users{Db};
        SqliteItemStore Items{Db};
        SqliteReservationStore Reservations{Db};
        SqliteTradeRecordStore Trades{Db};
        SqliteSellerApplicationStore Applications{Db};
        SqliteAuditRecordStore Audits{Db};
        SqliteOperationLogStore LogStore{Db};

        LogService Logs{LogStore};
        LoginService Login{Users};
        BuyerService Buyer{Users, Applications, Items, Reservations, Trades, Logs, Db};
        SellerService Seller{Users, Items, Reservations, Trades, Logs, Db};
        AdminService Admin{Users, Applications, Items, Audits, Reservations, Trades, Logs, Db};

    private:
        std::optional<User> UserSession;
};
