UCLASS()
class UNeonCombatHUDBuff_as : UNeonCombatHUDBuff
{
    ENeonBuffType BuffType = ENeonBuffType::None;
    float Duration = 0.0f;
    float DurationTimer = 0.0f;

    UPROPERTY()
    UNeonCombatHUDBuffList_as BuffList = nullptr;

    UPROPERTY(meta=(BindWidgetAnim),Transient)
    UWidgetAnimation AnimOut;
    UPROPERTY(meta=(BindWidgetAnim),Transient)
    UWidgetAnimation AnimIn;
    UPROPERTY(BindWidget)
    UBorder BorderColor;
    UPROPERTY(BindWidget)
    UProgressBar ProgressBar;
    UPROPERTY(BindWidget)
    UImage ImgIconBuff;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
    }
    
    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        System::ClearTimer(this, "OnTimeBuffProcess");
    }

    void InitBuffIcon(UNeonCombatHUDBuffList_as OwnerWidget, FBuffStatusNotify Notify)
    {//初始化图标
        BuffList = OwnerWidget;
        BuffType = Notify.BuffType;
        Duration = Notify.RemainingTime;
        TSoftObjectPtr<UTexture2D> BuffIcon = Notify.BuffIconPath;
        ImgIconBuff.SetBrushFromSoftTexture(BuffIcon,true);

        //ImgIconBuff.SetColorAndOpacity(Notify.BuffIconColor);
        ProgressBar.SetFillColorAndOpacity(Notify.BuffIconColor);
        BorderColor.SetContentColorAndOpacity(Notify.BuffIconColor);

        DurationTimer = Duration;
        PlayAnimationReverse(AnimIn, 0.5f);

        auto Handle = System::SetTimer(this, "OnTimeBuffProcess", 0.1f, false);
    }

    void ResetBuffIcon(float NewDuration)
    {
        Duration = NewDuration;
        DurationTimer = Duration;
    }

    void PlayRemoveBuffAnim()
    {
        PlayAnimationForward(AnimOut);
    }

    UFUNCTION()
    void RemoveFromBuffList()
    {
        BuffList.RemoveTargetBuffHud(this);
    }

    UFUNCTION()
    void OnTimeBuffProcess()
    {
        DurationTimer -= 0.1f;
        if(DurationTimer < 0)
        {
            DurationTimer = 0;
            return;
        }
        float PBNum = DurationTimer / Duration; 

        ProgressBar.SetPercent(PBNum);
        ImgIconBuff.SetRenderOpacity(PBNum);

        auto Handle = System::SetTimer(this, "OnTimeBuffProcess", 0.1f, false);
    }
}