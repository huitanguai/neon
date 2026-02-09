
struct FWW_ClearFaultData
{
    // [UpLeft:0, DownLeft:1, UpRight:2, DownRight:3]
    TMap<int32, bool> HasDestroyFlags;
    // int32 CurrentNum = 0;
    int32 TotalNum = 4;
}

class UWeatherWeapons_ClearFault : UWeatherWeapons_WidgetBase
{
    UPROPERTY(BindWidget)
    UWeatherWeapons_ClearFault_Item ClearFaultUpLeft;
    UPROPERTY(BindWidget)
    UWeatherWeapons_ClearFault_Item ClearFaultDownLeft;
    UPROPERTY(BindWidget)
    UWeatherWeapons_ClearFault_Item ClearFaultUpRight;
    UPROPERTY(BindWidget)
    UWeatherWeapons_ClearFault_Item ClearFaultDownRight;
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtSchedule;

    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;
    UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimOut;

    private TArray<TWeakObjectPtr<UWeatherWeapons_ClearFault_Item>> ClearFaults;
    private FWW_ClearFaultData Data;
    private bool bIsFirstUpdate = true;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        RegisterAnim(EWW_AnimType::Start, AnimStart);
        RegisterAnim(EWW_AnimType::Out, AnimOut);
    }

    void SetData(const FWW_ClearFaultData& InData)
    {
        ClearFaults.Empty();
        ClearFaults.Add(ClearFaultUpLeft);
        ClearFaults.Add(ClearFaultDownLeft);
        ClearFaults.Add(ClearFaultUpRight);
        ClearFaults.Add(ClearFaultDownRight);

        int32 DestroyedCount = 0;  
        for(auto& Ele : InData.HasDestroyFlags)
        {
            if(!Ele.GetValue())
                DestroyedCount++;
        }

        TxtSchedule.SetText(FText::FromString(f"[{DestroyedCount}/{InData.TotalNum}]"));

        if(bIsFirstUpdate && DestroyedCount != InData.TotalNum)     //还没清完 && 没播过AnimStart
        {
            PlayAnimBy(EWW_AnimType::Start);
        }
        else if(!bIsFirstUpdate && DestroyedCount == InData.TotalNum) //全部清除 && 播过AnimStart
        {
            PlayAnimBy(EWW_AnimType::Out);
        }

        for(int32 i = 0; i < 4; i++)
        {
            bool NewHasDestroable = InData.HasDestroyFlags.Contains(i) ? InData.HasDestroyFlags[i] : true;  //最新是否有破坏物
            bool OldHasDestroable = Data.HasDestroyFlags.Contains(i) ? Data.HasDestroyFlags[i] : true;      //原来是否有破坏物
            bool NewDestroy = OldHasDestroable == true && NewHasDestroable != OldHasDestroable;             //此次被破坏

            if(IsValid(ClearFaults[i].Get()))
            {
                if(bIsFirstUpdate)  //第一次更新
                {
                    if(NewHasDestroable)    //有可破坏物的才需要显示
                    {
                        ClearFaults[i].Get().SetVisibility(ESlateVisibility::Visible);
                        ClearFaults[i].Get().PlayAnimBy(EWW_AnimType::Start);
                    }
                    else
                    {
                        ClearFaults[i].Get().SetVisibility(ESlateVisibility::Collapsed);
                    }
                }
                else if(NewDestroy) //不是第一次更新 && 有新的被清除
                {
                    ClearFaults[i].Get().PlayAnimBy(EWW_AnimType::Out);
                }
            }
        }

        bIsFirstUpdate = false;
        Data = InData;
    }

    /** 播放子项动画 */
    // private void ClearFaultsPlayAnimBy(const EWW_AnimType& InType)
    // {
    //     int32 Len = Math::Min(ClearFaults.Num(), Data.HasDestroyFlags.Num());
    //     for(int32 i = 0; i < Len; i++)
    //     {
    //         if(Data.HasDestroyFlags[i] && IsValid(ClearFaults[i].Get()))
    //         {
    //             ClearFaults[i].Get().PlayAnimBy(InType);
    //         }
    //     }
    // }
}