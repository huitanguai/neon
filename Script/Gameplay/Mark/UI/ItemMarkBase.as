class UItemMarkBase : UIndicatorUserWidget
{
    
    UPROPERTY()
    private AActor _OwnerActor = nullptr;

    UPROPERTY()
    private FPlayerMarkData _MarkData;

    UPROPERTY()
    private FVector2D _Position = FVector2D::ZeroVector;

    UFUNCTION()
    void SetOwnerActor(AActor InOwnerActor)
    {
        _OwnerActor = InOwnerActor;
    }

    AActor GetOwnerActor()
    {
        return _OwnerActor;
    }

    void SetPlayerMarkData(FPlayerMarkData InMarkData)
    {
        _MarkData = InMarkData;
    }

    FPlayerMarkData GetPlayerMarkData()
    {
        return _MarkData;
    }

    UFUNCTION()
    void SetItemTipUI(bool bShowTip, bool bChangeAlpha)
    {

    }

    UFUNCTION()
    void SetItemDis(float InDis)
    {

    }

    UFUNCTION()
    void SetItemIcon(FName IconName)
    {
        
    }

    UFUNCTION()
    void SetMemberRespond(int64 OwnedMarkPlayerUID, int64 RespondPlayerUID, int32 InSelectIndex)
    {

    }

    UFUNCTION()
    void ReverseAnim()
    {
        
    }

    UFUNCTION()
    void PlayAnimIn()
    {

    }

    UFUNCTION()
    void SetPosition(FVector2D InPosition)
    {
        _Position = InPosition;
    }

    UFUNCTION()
    FVector2D GetPosition()
    {
        return _Position;
    }

    UFUNCTION(BlueprintOverride)
    void BindIndicator(UIndicatorDescriptor Indicator)
    {
        // Log("UItemMarkBase BindIndicatorAs");
        ReverseAnim();
        auto Widget = ViewUtil::GetWndBaseByWndName(GameMainWndName::MarkTipContainer);
        UMarkTipContain MarkTipContain = Cast<UMarkTipContain>(Widget);

        UMarkMgr MarkMgr = Cast<UMarkMgr>(Indicator.GetDataObject());
        if(nullptr == MarkMgr) return;
        // SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        MarkMgr.OnCreateIndicatorWidget(this, MarkTipContain.MarkItemList);
    }

    UFUNCTION(BlueprintOverride)
    void UnbindIndicator(const UIndicatorDescriptor Indicator)
    {
        // SetVisibility(ESlateVisibility::Collapsed);
        // Log("UItemMarkBase UnbindIndicatorAs");
    }
}