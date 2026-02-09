UCLASS()
class UTaskCountdown:UUserWidget
{
    int64 LeftTime;
    FString TimeStr;

    UPROPERTY(BindWidget)
    UCommonTextBlock MissionCoutdown_Time;

    int32 LastMsgTime = 0;

    void OnShow()
    {
        LastMsgTime = 0;
        FTaskLevelDesc_ST InLevelData;
        bool bHas = UTaskDataProvider::Get().GetLevelDataRef(InLevelData);
        if(bHas)
        {
            if(!InLevelData.MsgTimeList.IsEmpty())
            {
                LastMsgTime = InLevelData.MsgTimeList[InLevelData.MsgTimeList.Num()- 1].LeftTime;
            }
        }
    }
    
    UFUNCTION(BlueprintOverride)
    void Tick(FGeometry MyGeometry, float InDeltaTime)
    {
        int64 GameOverTime = TaskUtil_ST::GetGameOverTime();
        if(GameOverTime > 0)
        {
            LeftTime = TaskUtil_ST::GetGameOverTime() - TaskUtil::GetServerTime();
            if(LeftTime < 0)
            {
                LeftTime = 0;
            }
            TimeStr = TaskUtil::SecondsToHMS(LeftTime);
            MissionCoutdown_Time.SetText(FText::FromString(TimeStr));
            if(LastMsgTime != 0 && LastMsgTime >= LeftTime)
            {
                MissionCoutdown_Time.SetColorAndOpacity(FSlateColor(FColor::FromHex("#9F0E0EFF")));
            }else
            {
                MissionCoutdown_Time.SetColorAndOpacity(FSlateColor(FColor::FromHex("#FFFFFFFF")));
            }
        }
        
         
    }
}