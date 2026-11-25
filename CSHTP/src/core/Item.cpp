#include"Item.h"

#include<string>

namespace
{
    bool IsValidCategory(Category ItemCategory)
    {
        switch (ItemCategory)
        {
        case Category::Textbook:
        case Category::Digital:
        case Category::Clothing:
        case Category::DailyGoods:
            return true;
        }
        return false;
    }

    bool IsValidCondition(Condition ItemCondition)
    {
        switch (ItemCondition)
        {
        case Condition::BrandNew:
        case Condition::LikeNew:
        case Condition::Flawed:
            return true;
        }
        return false;
    }

    // 内容规则只写一处，创建、修改、可提交判断共用
    bool IsValidInfo(const ItemInfo& Info)
    {
        if (Info.Title.empty() || Info.Description.empty())
        {
            return false;
        }
        if (Info.TradeLocation.empty() || Info.Contact.empty())
        {
            return false;
        }
        if (!IsValidCategory(Info.ItemCategory) || !IsValidCondition(Info.ItemCondition))
        {
            return false;
        }
        return Info.PriceCents > 0;
    }
}

std::optional<Item> Item::CreateDraft(const ItemInfo& Info, const std::string& SellerID)
{
    if (SellerID.empty() || !IsValidInfo(Info))
    {
        return std::nullopt;
    }

    Item Draft;
    Draft.ItemID = "";
    Draft.Title = Info.Title;
    Draft.Description = Info.Description;
    Draft.ItemCategory = Info.ItemCategory;
    Draft.PriceCents = Info.PriceCents;
    Draft.ItemCondition = Info.ItemCondition;
    Draft.TradeLocation = Info.TradeLocation;
    Draft.Contact = Info.Contact;
    Draft.Status = ItemStatus::Draft;
    Draft.PublishedAtMs = 0;
    Draft.RejectReason = std::nullopt;
    Draft.SellerID = SellerID;
    Draft.ClaimedBy = std::nullopt;
    Draft.ClaimedAtMs = 0;
    return Draft;
}

bool Item::IsContentComplete() const
{
    ItemInfo Info;
    Info.Title = Title;
    Info.Description = Description;
    Info.ItemCategory = ItemCategory;
    Info.PriceCents = PriceCents;
    Info.ItemCondition = ItemCondition;
    Info.TradeLocation = TradeLocation;
    Info.Contact = Contact;
    return IsValidInfo(Info);
}

bool Item::IsVisibleTo(Role ViewerRole, const std::string& ViewerID) const
{
    const bool IsOwner = !ViewerID.empty() && ViewerID == SellerID;

    switch (Status)
    {
    case ItemStatus::Draft:
    case ItemStatus::Rejected:
        return IsOwner;
    case ItemStatus::PendingReview:
    case ItemStatus::OffShelf:
    case ItemStatus::ViolationOffShelf:
        return IsOwner || ViewerRole == Role::Admin;
    case ItemStatus::Published:
    case ItemStatus::Confirmed:
    case ItemStatus::Traded:
        return true;
    }
    return false;
}

bool Item::SubmitForReview()
{
    if ((Status != ItemStatus::Draft && Status != ItemStatus::Rejected) || !IsContentComplete())
    {
        return false;
    }

    Status = ItemStatus::PendingReview;
    RejectReason = std::nullopt;
    ClaimedBy = std::nullopt;
    ClaimedAtMs = 0;
    return true;
}

bool Item::Approve(long long NowMs)
{
    if (Status != ItemStatus::PendingReview || NowMs <= 0)
    {
        return false;
    }

    Status = ItemStatus::Published;
    PublishedAtMs = NowMs;
    RejectReason = std::nullopt;
    ClaimedBy = std::nullopt;
    ClaimedAtMs = 0;
    return true;
}

bool Item::Reject(const std::string& Reason)
{
    if (Status != ItemStatus::PendingReview || Reason.empty())
    {
        return false;
    }

    Status = ItemStatus::Rejected;
    RejectReason = Reason;
    ClaimedBy = std::nullopt;
    ClaimedAtMs = 0;
    return true;
}

bool Item::Confirm()
{
    if (Status != ItemStatus::Published)
    {
        return false;
    }

    Status = ItemStatus::Confirmed;
    return true;
}

bool Item::CompleteTrade()
{
    if (Status != ItemStatus::Confirmed)
    {
        return false;
    }

    Status = ItemStatus::Traded;
    return true;
}

bool Item::Modify(const ItemInfo& Info)
{
    // 交易中、已成交、已下架的商品不再接受内容修改
    if (Status != ItemStatus::Draft && Status != ItemStatus::Rejected &&
        Status != ItemStatus::Published)
    {
        return false;
    }
    if (!IsValidInfo(Info))
    {
        return false;
    }

    Title = Info.Title;
    Description = Info.Description;
    ItemCategory = Info.ItemCategory;
    PriceCents = Info.PriceCents;
    ItemCondition = Info.ItemCondition;
    TradeLocation = Info.TradeLocation;
    Contact = Info.Contact;
    return true;
}

bool Item::OffShelf()
{
    if (Status != ItemStatus::Published && Status != ItemStatus::Confirmed)
    {
        return false;
    }

    Status = ItemStatus::OffShelf;
    return true;
}

bool Item::ViolationOffShelf()
{
    if (Status != ItemStatus::Published && Status != ItemStatus::Confirmed)
    {
        return false;
    }

    Status = ItemStatus::ViolationOffShelf;
    ClaimedBy = std::nullopt;
    ClaimedAtMs = 0;
    return true;
}

bool Item::ClaimForReview(const std::string& AdminID, long long NowMs)
{
    if (Status != ItemStatus::PendingReview || AdminID.empty() || NowMs <= 0)
    {
        return false;
    }
    if (ClaimedBy.has_value() && ClaimedBy.value() != AdminID)
    {
        return false;
    }

    ClaimedBy = AdminID;
    ClaimedAtMs = NowMs;
    return true;
}

bool Item::ReleaseReviewClaim(const std::string& AdminID)
{
    if (Status != ItemStatus::PendingReview || AdminID.empty())
    {
        return false;
    }
    if (!ClaimedBy.has_value() || ClaimedBy.value() != AdminID)
    {
        return false;
    }

    ClaimedBy = std::nullopt;
    ClaimedAtMs = 0;
    return true;
}
