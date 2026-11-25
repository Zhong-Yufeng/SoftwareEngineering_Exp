#include<atomic>
#include<filesystem>
#include<functional>
#include<string>
#include<thread>
#include<vector>

#include"test.h"
#include"User.h"
#include"Item.h"
#include"ServiceCommon.h"
#include"LogService.h"
#include"BuyerService.h"
#include"SellerService.h"
#include"AdminService.h"
#include"SqliteDatabase.h"
#include"SqliteUserStore.h"
#include"SqliteItemStore.h"
#include"SqliteReservationStore.h"
#include"SqliteTradeRecordStore.h"
#include"SqliteSellerApplicationStore.h"
#include"SqliteAuditRecordStore.h"
#include"SqliteOperationLogStore.h"

using Test::Check;

namespace
{
    long long FixedNow()
    {
        return 5000LL;
    }

    ItemInfo MakeInfo(const std::string& Title, long long PriceCents)
    {
        ItemInfo Info;
        Info.Title = Title;
        Info.Description = Title + " 的描述";
        Info.ItemCategory = Category::Textbook;
        Info.PriceCents = PriceCents;
        Info.ItemCondition = Condition::LikeNew;
        Info.TradeLocation = "一食堂";
        Info.Contact = "QQ 10001";
        return Info;
    }

    // 每个并发单位一套独立的数据库连接、存储与服务，模拟独立进程
    struct Bundle
    {
        SqliteDatabase Db;
        SqliteUserStore Users{Db};
        SqliteItemStore Items{Db};
        SqliteReservationStore Reservations{Db};
        SqliteTradeRecordStore Trades{Db};
        SqliteSellerApplicationStore Applications{Db};
        SqliteAuditRecordStore Audits{Db};
        SqliteOperationLogStore LogStore{Db};
        LogService Logs{LogStore, FixedNow};
        BuyerService Buyers{Users, Applications, Items, Reservations, Trades,
                            Logs, Db, FixedNow, 3};
        SellerService Sellers{Users, Items, Reservations, Trades, Logs, Db, FixedNow};
        AdminService Admins{Users, Applications, Items, Audits, Reservations, Trades,
                            Logs, Db, FixedNow};
    };

    void RemoveDb(const std::filesystem::path& Path)
    {
        std::error_code Ec;
        std::filesystem::remove(Path, Ec);
        std::filesystem::remove(std::filesystem::path(Path.string() + "-wal"), Ec);
        std::filesystem::remove(std::filesystem::path(Path.string() + "-shm"), Ec);
    }

    // 让所有线程在起跑线等待，尽量同时发起写操作
    void RunConcurrent(int Count, const std::function<void(int)>& Body)
    {
        std::atomic<int> Ready{0};
        std::atomic<bool> Go{false};
        std::vector<std::thread> Threads;
        Threads.reserve(static_cast<std::size_t>(Count));
        for (int Index = 0; Index < Count; ++Index)
        {
            Threads.emplace_back([&, Index]()
            {
                Ready.fetch_add(1);
                while (!Go.load())
                {
                    std::this_thread::yield();
                }
                Body(Index);
            });
        }
        while (Ready.load() < Count)
        {
            std::this_thread::yield();
        }
        Go.store(true);
        for (std::thread& Worker : Threads)
        {
            Worker.join();
        }
    }

    std::string MakeSeller(Bundle& B, const std::string& Phone, const std::string& Nickname)
    {
        std::string Error;
        const auto Seller = B.Buyers.Register(Phone, "STD" + Phone, "123456", Nickname,
                                              "10001", &Error);
        if (!Seller.has_value())
        {
            return "";
        }
        const auto Application = B.Buyers.ApplyForSeller(Seller->UserID, Nickname + "真名", &Error);
        if (!Application.has_value())
        {
            return "";
        }
        const auto Admin = B.Admins.IssueAdminAccount("admin" + Phone, "123456", "管理员", &Error);
        if (!Admin.has_value())
        {
            return "";
        }
        if (!B.Admins.ApproveApplication(Admin->UserID, Application->ApplicationID, &Error))
        {
            return "";
        }
        return Seller->UserID;
    }

    std::string MakeAdmin(Bundle& B, const std::string& Account)
    {
        std::string Error;
        const auto Admin = B.Admins.IssueAdminAccount(Account, "123456", "管理员" + Account, &Error);
        return Admin.has_value() ? Admin->UserID : "";
    }
}

void RunConcurrencyTests()
{
    namespace fs = std::filesystem;

    // 多轮重复，覆盖 SQLite 锁竞争的不同时序
    for (int Round = 0; Round < 100; ++Round)
    {
        const fs::path DbPath = fs::temp_directory_path()
            / ("cshtp_concurrency_" + std::to_string(Round) + ".db");
        RemoveDb(DbPath);
        const std::string Path = DbPath.string();

        // ---------- 场景一：K=3，8 个买家并发预约同一商品 ----------
        {
            Bundle Setup;
            Check(Setup.Db.Open(Path), "并发预约：数据库打开");
            const std::string SellerID = MakeSeller(Setup, "1380000" + std::to_string(1000 + Round), "卖家");
            Check(!SellerID.empty(), "并发预约：卖家准备完成");

            std::string Error;
            const auto Draft = Setup.Sellers.CreateDraft(SellerID, MakeInfo("并发商品", 1000), &Error);
            Check(Draft.has_value(), "并发预约：商品创建");
            Check(Setup.Sellers.SubmitForReview(SellerID, Draft->ItemID, &Error), "并发预约：提交审核");
            const auto Admin = Setup.Admins.IssueAdminAccount("audit" + std::to_string(Round),
                                                              "123456", "审核员", &Error);
            Check(Admin.has_value(), "并发预约：管理员创建");
            Check(Setup.Admins.ApproveItem(Admin->UserID, Draft->ItemID, &Error), "并发预约：商品发布");

            std::vector<std::string> Buyers;
            for (int Index = 0; Index < 8; ++Index)
            {
                const auto Buyer = Setup.Buyers.Register("1390000" + std::to_string(2000 + Index),
                                                         "S" + std::to_string(2000 + Index),
                                                         "123456", "买家" + std::to_string(Index),
                                                         "10002", &Error);
                Check(Buyer.has_value(), "并发预约：买家创建");
                if (Buyer.has_value())
                {
                    Buyers.push_back(Buyer->UserID);
                }
            }

            std::atomic<int> Success{0};
            std::atomic<int> Errors{0};
            RunConcurrent(8, [&](int Index)
            {
                if (static_cast<std::size_t>(Index) >= Buyers.size())
                {
                    Errors.fetch_add(1);
                    return;
                }
                Bundle Worker;
                if (!Worker.Db.Open(Path))
                {
                    Errors.fetch_add(1);
                    return;
                }
                std::string LocalError;
                const auto Order = Worker.Buyers.Reserve(Buyers[static_cast<std::size_t>(Index)],
                                                         Draft->ItemID, &LocalError);
                if (Order.has_value())
                {
                    Success.fetch_add(1);
                }
            });

            Check(Errors.load() == 0, "并发预约：所有连接正常");
            Check(Success.load() == 3, "并发预约：成功数等于上限 3");
            Check(Setup.Reservations.ListByItem(Draft->ItemID).size() == 3,
                  "并发预约：数据库内恰好 3 条预约");
        }
        RemoveDb(DbPath);

        // ---------- 场景二：两个管理员并发审核同一待审核商品 ----------
        {
            Bundle Setup;
            Check(Setup.Db.Open(Path), "并发审核商品：数据库打开");
            const std::string SellerID = MakeSeller(Setup, "1370000" + std::to_string(1000 + Round), "卖家");
            std::string Error;
            const auto Draft = Setup.Sellers.CreateDraft(SellerID, MakeInfo("待审核商品", 1200), &Error);
            Check(Draft.has_value(), "并发审核商品：商品创建");
            Check(Setup.Sellers.SubmitForReview(SellerID, Draft->ItemID, &Error), "并发审核商品：提交审核");

            const std::string FirstAdmin = MakeAdmin(Setup, "claimA" + std::to_string(Round));
            const std::string SecondAdmin = MakeAdmin(Setup, "claimB" + std::to_string(Round));
            std::vector<std::string> Admins{FirstAdmin, SecondAdmin};
            std::atomic<int> Success{0};

            RunConcurrent(2, [&](int Index)
            {
                Bundle Worker;
                if (!Worker.Db.Open(Path))
                {
                    return;
                }
                std::string LocalError;
                if (Worker.Admins.ApproveItem(Admins[static_cast<std::size_t>(Index)],
                                              Draft->ItemID, &LocalError))
                {
                    Success.fetch_add(1);
                }
            });

            Check(Success.load() == 1, "并发审核商品：恰好一个管理员审核成功");
            Check(Setup.Audits.ListByItem(Draft->ItemID).size() == 1,
                  "并发审核商品：审核记录只有一条");
            const auto ReloadedItem = Setup.Items.FindByID(Draft->ItemID);
            Check(ReloadedItem.has_value() && ReloadedItem->Status == ItemStatus::Published,
                  "并发审核商品：商品状态已发布");
        }
        RemoveDb(DbPath);

        // ---------- 场景三：两个管理员并发审核同一卖家申请 ----------
        {
            Bundle Setup;
            Check(Setup.Db.Open(Path), "并发审核申请：数据库打开");
            std::string Error;
            const auto Applicant = Setup.Buyers.Register("1360000" + std::to_string(1000 + Round),
                                                         "S" + std::to_string(3000 + Round),
                                                         "123456", "申请人", "10003", &Error);
            Check(Applicant.has_value(), "并发审核申请：申请人创建");
            const auto Application = Setup.Buyers.ApplyForSeller(Applicant->UserID, "申请真名", &Error);
            Check(Application.has_value(), "并发审核申请：申请创建");

            const std::string FirstAdmin = MakeAdmin(Setup, "appA" + std::to_string(Round));
            const std::string SecondAdmin = MakeAdmin(Setup, "appB" + std::to_string(Round));
            std::vector<std::string> Admins{FirstAdmin, SecondAdmin};
            std::atomic<int> Success{0};

            RunConcurrent(2, [&](int Index)
            {
                Bundle Worker;
                if (!Worker.Db.Open(Path))
                {
                    return;
                }
                std::string LocalError;
                if (Worker.Admins.ApproveApplication(Admins[static_cast<std::size_t>(Index)],
                                                     Application->ApplicationID, &LocalError))
                {
                    Success.fetch_add(1);
                }
            });

            Check(Success.load() == 1, "并发审核申请：恰好一个管理员审核成功");
            const auto ReloadedApplication = Setup.Applications.FindByID(Application->ApplicationID);
            const auto ReloadedApplicant = Setup.Users.FindByID(Applicant->UserID);
            Check(ReloadedApplication.has_value()
                  && ReloadedApplication->AuditStatus == ApplicationStatus::Approved,
                  "并发审核申请：申请状态已通过");
            Check(ReloadedApplicant.has_value() && ReloadedApplicant->UserRole == Role::Seller,
                  "并发审核申请：申请人角色转为卖家");
        }
        RemoveDb(DbPath);
    }
}
