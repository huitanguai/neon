struct FWW_DetectionMarkData
{
    // [UpLeft, DownLeft, UpRight, DownRight]
    TArray<bool> HasDestroyFlags;
    FString TipTextKey;
    EWW_AnimType AnimType = EWW_AnimType::None;
}

class UWeatherWeapons_DetectionMark : UWeatherWeapons_WidgetBase
{
    UPROPERTY(BindWidget)
    UWeatherWeapons_DetectionMark_Item DetectionMark_UpLeft;
    UPROPERTY(BindWidget)
    UWeatherWeapons_DetectionMark_Item DetectionMark_UpRight;
    UPROPERTY(BindWidget)
    UWeatherWeapons_DetectionMark_Item DetectionMark_DownRight;
    UPROPERTY(BindWidget)
    UWeatherWeapons_DetectionMark_Item DetectionMark_DownLeft;
    UPROPERTY(BindWidget)
    UMissionCom_Tips WBP_MissionCom_Tips;

    private TArray<TWeakObjectPtr<UWeatherWeapons_DetectionMark_Item>> DetectionMarks;

    private FWW_DetectionMarkData Data;

    void SetData(const FWW_DetectionMarkData& InData)
    {
        Data = InData;

        DetectionMarks.Empty();
        DetectionMarks.Add(DetectionMark_UpLeft);
        DetectionMarks.Add(DetectionMark_UpRight);
        DetectionMarks.Add(DetectionMark_DownRight);
        DetectionMarks.Add(DetectionMark_DownLeft);

        int32 Len = Math::Min(DetectionMarks.Num(), InData.HasDestroyFlags.Num());
        for(int32 i = 0; i < Len; i++)
        {
            if(IsValid(DetectionMarks[i].Get()))
            {
                DetectionMarks[i].Get().SetVisibility(
                    Data.HasDestroyFlags[i] ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
            }
        }

        PlayAnimBy(InData.AnimType);
    }

    void PlayAnimBy(const EWW_AnimType& InType) override
    {
        Super::PlayAnimBy(InType);

        SubWidgetPlayAnimBy(InType);
    }

    /** 播放子项动画 */
    private void SubWidgetPlayAnimBy(const EWW_AnimType& InType)
    {
        int32 Len = Math::Min(DetectionMarks.Num(), Data.HasDestroyFlags.Num());
        for(int32 i = 0; i < Len; i++)
        {
            if(Data.HasDestroyFlags[i] && IsValid(DetectionMarks[i].Get()))
            {
                DetectionMarks[i].Get().PlayAnimBy(InType);
            }
        }

        if(!Data.TipTextKey.IsEmpty())
        {
            if(InType == EWW_AnimType::Start)
                WBP_MissionCom_Tips.PlayAnimBy(EMO_ProgressAnimType::Start, true, Data.TipTextKey);
            else if(InType == EWW_AnimType::Out)
                WBP_MissionCom_Tips.PlayAnimBy(EMO_ProgressAnimType::Out, true, Data.TipTextKey);
        }
    }
}