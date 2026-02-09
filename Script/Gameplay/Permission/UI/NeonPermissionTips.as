class UNeonPermissionTips : UUserWidget //容器等物品上显示：授权中，授权完成动效UI
{
    UPROPERTY(BindWidget)
    UCommonTextBlock TxtTitle;

    UPROPERTY(EditAnywhere, Category = "Config")
    float32 DelayShowTime = 2.f;//延迟显示时间

    UPROPERTY(EditAnywhere, Category = "Config")
    float32 InProgressTime = 2.f;//授权动画结束时间

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        Log(f"UNeonPermissionTips Construct");

        SetVisibility(ESlateVisibility::Collapsed);

        System::SetTimerByName(this, n"ShowStep1", DelayShowTime, false);
    }
    
    UFUNCTION(BlueprintOverride)
    private void Destruct()
    {
        Log(f"UNeonPermissionTips Destruct");
    }

    UFUNCTION()
    void ShowStep1()
    {
        SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        //授权中
        _SetTitle("PermissionInProgress");
        System::SetTimerByName(this, n"ShowStep2", InProgressTime, false);
    }

    UFUNCTION()
    void ShowStep2()
    {
        //授权完成
        _SetTitle("PermissionSuccess");
    }

    //设置标题
    private void _SetTitle(FString TxtID)
    {
        FText TxtStr = NeonL10N::GetCodeText(TxtID);
        TxtTitle.SetText(TxtStr);
    }
}