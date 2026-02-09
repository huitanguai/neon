class UNeon3DModelShow : UCommonUserWidget
{
    UPROPERTY(meta=(BindWidget))
    UImage ImageRT;

    UPROPERTY(EditAnywhere)
    TSoftObjectPtr<UWorld> ModelLevel;

    UNeon3DModelShowASSubSystem Neon3DModelShowSys = nullptr;
    
    private FVector2D LastMousePosition;
    private bool bIsDragging = false;

    UFUNCTION(BlueprintOverride)
    private void Construct()
    {
        Neon3DModelShowSys = UNeonClientSysMgr::Get().Neon3DModelShowSys;
        if(Neon3DModelShowSys.IsValid_())
        {
            Neon3DModelShowSys.Create3DModelLevel(ModelLevel);
            Neon3DModelShowSys.LevelLoadedEvent.AddUFunction(this, n"OnModelShowLevelLoaded");
        }
        ImageRT.SetVisibility(ESlateVisibility::Collapsed);
    }
    
    UFUNCTION(BlueprintOverride)
    private void Destruct()
    {
        if(Neon3DModelShowSys.IsValid_())
        {
            Neon3DModelShowSys.LevelLoadedEvent.UnbindObject(this);
            Neon3DModelShowSys.Destroy3DModelLevel();
        }
    }

    UFUNCTION()
    private void OnModelShowLevelLoaded(ULevelStreaming LevelStreaming)
    {
         if(Neon3DModelShowSys.IsValid_())
        {
            Neon3DModelShowSys.SetImageByCameraID(1, ImageRT);
        }
    }

    void SetCaptureTarger(const FVector2D& InCapturePosition)
    {
        bIsDragging = true;
        LastMousePosition = InCapturePosition;
    }

    void SetCaptureCurrentPos(const FVector2D& CurrentMousePosition)
    {
        if (!bIsDragging) return;
        FVector2D MouseDelta = CurrentMousePosition - LastMousePosition;
        LastMousePosition = CurrentMousePosition;
        if (Neon3DModelShowSys.IsValid_())
        {
            float PitchDelta = MouseDelta.Y * 0.05f;
            float YawDelta = -MouseDelta.X * 0.05f;
            Neon3DModelShowSys.RotateTargetActor(PitchDelta, YawDelta);
        }
    }
    
    void SetCaptureEnd()
    {
        bIsDragging = false;
        if (Neon3DModelShowSys.IsValid_())
        {
            Neon3DModelShowSys.StartInterpolateToInitialRotation();
        }
    }
}