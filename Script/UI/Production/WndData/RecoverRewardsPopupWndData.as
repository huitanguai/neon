// 回收获得道具弹窗数据
class URecoverRewardsPopupWndData : UWndData
{
    UPROPERTY()
    TArray<FProductionRewardEntry> RewardList;

    void SetRewards(TArray<FProductionRewardEntry> InList)
    {
        RewardList = InList;
    }

    int32 GetRewardCount() const
    {
        return RewardList.Num();
    }

    FProductionRewardEntry GetRewardByIndex(int32 Index) const
    {
        if(RewardList.IsValidIndex(Index))
        {
            return RewardList[Index];
        }
        return FProductionRewardEntry();
    }
}
