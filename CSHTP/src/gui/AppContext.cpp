#include "AppContext.h"

#include <filesystem>
#include <string>
#include <utility>

bool AppContext::Open(const std::string& DbPath)
{
    std::error_code Ignored;
    const std::filesystem::path Path = std::filesystem::u8path(DbPath);
    if (Path.has_parent_path())
    {
        std::filesystem::create_directories(Path.parent_path(), Ignored);
    }

    if (!Db.Open(DbPath))
    {
        LastError = Db.LastError();
        return false;
    }
    return true;
}

std::optional<User> AppContext::ReloadCurrentUser()
{
    if (!UserSession.has_value())
    {
        return std::nullopt;
    }
    const auto Fresh = Users.FindByID(UserSession->UserID);
    if (Fresh.has_value())
    {
        UserSession = Fresh;
    }
    return UserSession;
}

bool AppContext::SeedDemoData()
{
    if (Users.Size() > 0)
    {
        return true;
    }

    std::string Error;
    const auto AdminUser = Admin.IssueAdminAccount("admin", "admin123", "平台管理员", &Error);
    if (!AdminUser.has_value())
    {
        LastError = Error;
        return false;
    }
    const std::string AdminID = AdminUser->UserID;

    const auto Wang = Buyer.Register("13800000001", "241220001", "123456", "王同学", "100001", &Error);
    const auto Li = Buyer.Register("13800000002", "241220002", "123456", "李同学", "100002", &Error);
    const auto Chen = Buyer.Register("13800000003", "241220003", "123456", "陈同学", "100003", &Error);
    if (!Wang.has_value() || !Li.has_value() || !Chen.has_value())
    {
        LastError = Error;
        return false;
    }

    for (const auto& Pair : {std::make_pair(Wang->UserID, std::string("王小明")),
                             std::make_pair(Li->UserID, std::string("李小红"))})
    {
        const auto Application = Buyer.ApplyForSeller(Pair.first, Pair.second, &Error);
        if (!Application.has_value())
        {
            LastError = Error;
            return false;
        }
        if (!Admin.ApproveApplication(AdminID, Application->ApplicationID, &Error))
        {
            LastError = Error;
            return false;
        }
    }

    const auto MakeItem = [&](const std::string& SellerID,
                              const std::string& Title,
                              const std::string& Description,
                              Category ItemCategory,
                              long long PriceCents,
                              Condition ItemCondition,
                              const std::string& TradeLocation,
                              const std::string& Contact,
                              bool Publish) -> bool
    {
        ItemInfo Info;
        Info.Title = Title;
        Info.Description = Description;
        Info.ItemCategory = ItemCategory;
        Info.PriceCents = PriceCents;
        Info.ItemCondition = ItemCondition;
        Info.TradeLocation = TradeLocation;
        Info.Contact = Contact;

        const auto Draft = Seller.CreateDraft(SellerID, Info, &Error);
        if (!Draft.has_value())
        {
            LastError = Error;
            return false;
        }
        if (!Seller.SubmitForReview(SellerID, Draft->ItemID, &Error))
        {
            LastError = Error;
            return false;
        }
        if (Publish && !Admin.ApproveItem(AdminID, Draft->ItemID, &Error))
        {
            LastError = Error;
            return false;
        }
        return true;
    };

    const std::string WangID = Wang->UserID;
    const std::string LiID = Li->UserID;

    if (!MakeItem(WangID, "高等数学（第七版）教材", "大一高数教材，笔记很少，无破损",
                  Category::Textbook, 1200, Condition::LikeNew, "东区食堂门口", "QQ 100001", true) ||
        !MakeItem(WangID, "罗技 M185 无线鼠标", "自用一年，功能正常，送电池",
                  Category::Digital, 3500, Condition::LikeNew, "图书馆一楼大厅", "QQ 100001", true) ||
        !MakeItem(LiID, "LED 护眼台灯", "三档亮度，灯罩有一道划痕，不影响使用",
                  Category::DailyGoods, 2000, Condition::Flawed, "西区宿舍 3 号楼", "QQ 100002", true) ||
        !MakeItem(LiID, "优衣库连帽卫衣 L 码", "全新未拆吊牌，买大了一号",
                  Category::Clothing, 4500, Condition::BrandNew, "南门快递点", "QQ 100002", true) ||
        !MakeItem(WangID, "87 键机械键盘", "青轴，带原装包装",
                  Category::Digital, 12000, Condition::LikeNew, "东区食堂门口", "QQ 100001", false))
    {
        return false;
    }

    return true;
}
