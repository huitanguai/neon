enum EMO_ProgressItemStage
{
    None,
    Active,
    Deactive,
}

struct FMO_Progress_ItemData
{
    UPROPERTY(EditAnywhere)
    EMO_ProgressItemStage Stage = EMO_ProgressItemStage::None;
}

class UMissionCom_Progress_Item : UUserWidget
{
    UPROPERTY(BindWidget)
    private UCommonActivatableWidgetSwitcher SwitcherStage;

    void SetData(const FMO_Progress_ItemData& InData)
    {
        int32 StageIndex = 0;
        if(InData.Stage == EMO_ProgressItemStage::Active)
            StageIndex = 0;
        else if(InData.Stage == EMO_ProgressItemStage::Deactive)
            StageIndex = 1;
            
        SwitcherStage.SetActiveWidgetIndex(StageIndex);
    }
}