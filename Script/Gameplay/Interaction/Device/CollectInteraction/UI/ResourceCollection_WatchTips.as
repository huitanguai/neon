struct FWatchTipsData
{
    FMO_StageTipsData StageTipsData;
}

class UResourceCollection_WatchTips : UNeonCommonUserWidgetBase
{
    UPROPERTY(BindWidget)
    UMissionOperation_StageTips WBP_MissionOperation_StageTips;
    

    void SetData(FWatchTipsData InData)
    {
        WBP_MissionOperation_StageTips.SetData(InData.StageTipsData);
    }
    
}