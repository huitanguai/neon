// 制作获得道具弹窗数据
struct FProductionRewardEntry
{
    int32 ItemCfgID = 0;
    int32 Count = 0;
}

class UProductionRewardsPopupWndData : UWndData
{
    UPROPERTY()
    int32 ItemCfgID = 0;
    UPROPERTY()
    int32 Count = 0;

    void SetReward(int32 InItemCfgID, int32 InCount)
    {
        ItemCfgID = InItemCfgID;
        Count = InCount;
    }
}
