class UNeonLargeMapUserWidgetScanAnimation : UUserWidget
{
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimsScanning;

    UPROPERTY(Category="Config",Meta=(ToolTip="扫描速度缩放"))
    double ScanSpeedScale = 1.6;

    FNeonMapScanInfo Info;
    ANeonLargeMap LargeMap;
    UNeonLargeMapDetailsWnd MapDetailsWnd; 
    double ScanAnimStartTime = 0.0;

    UFUNCTION(BlueprintEvent)
    void PlayScanningAnim()
    {
        double WorldToPixelScale;
        FVector2D Position = NeonMap::ProjectWorldToCaptureUI(LargeMap.SceneCapture, Info.Location,
            LargeMap.MapScale, LargeMap.MapSize,WorldToPixelScale);
        SetRenderTranslation(Position);

        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this, n"OnAnimsScanningFinished");
        BindToAnimationFinished(AnimsScanning, InDelegate);

		MapDetailsWnd.OnPostTickFired.AddUFunction(this, n"PostTick");

        ScanAnimStartTime = GetWorld().GetTimeSeconds();
        PlayAnimation(AnimsScanning, 0, 1);
    }

    void HideScanedTaskItems()
    {
        SetItemsVisibility(ESlateVisibility::Collapsed);
    }

    void ShowScanedTaskItems()
    {
        SetItemsVisibility(ESlateVisibility::SelfHitTestInvisible);
    }

    void SetItemsVisibility(ESlateVisibility Visibility)
    {
        for (auto& MainTaskItem : MapDetailsWnd.MainTaskItemCache)
        {
            auto TaskGuid = MainTaskItem.GetKey();
            if (Info.POIStatusMap.Contains(TaskGuid))
            {
                if (IsValid(MainTaskItem.GetValue()))
                {
                    MainTaskItem.GetValue().SetVisibility(Visibility);
                }
            }
        }

        for (auto BranchTaskItem : MapDetailsWnd.BranchTaskItemCache)
        {
            auto TaskGuid = BranchTaskItem.GetKey();
            if (Info.POIStatusMap.Contains(TaskGuid))
            {
                if (IsValid(BranchTaskItem.GetValue()))
                {
                    BranchTaskItem.GetValue().SetVisibility(Visibility);
                }
            }
        }
    }

    UFUNCTION(BlueprintEvent)
    void OnAnimsScanningFinished()
    {
		MapDetailsWnd.OnPostTickFired.Unbind(this, n"PostTick");

        //动画播放完毕之后再清空当前的
        if(LargeMap != nullptr && LargeMap.MapComponent != nullptr)
        {
            LargeMap.MapComponent.ScanedInfoCache.Remove(Info);
        }

        ShowScanedTaskItems();
        RemoveFromParent();
    }

    void UpdatePOIItem(FGuid TaskGuid, UNeonLargeMapUserWidgetIconBase Wgt, double ActivePct)
    {
        if (Info.POIStatusMap.Contains(TaskGuid))
        {
            auto& Status = Info.POIStatusMap[TaskGuid];
            if (!Status.bScanedAniPlayed)
            {
                auto DesiredSize = GetDesiredSize();
                auto RootTranslation = GetRenderTransform().Translation;
                auto Translation = Wgt.GetRenderTransform().Translation;
                auto HalfSize = DesiredSize * 0.5f;
                auto Radius = Math::Max(HalfSize.X, HalfSize.Y);
                auto Distance = RootTranslation.Distance(Translation);
                if(Distance <= Radius * ActivePct * ScanSpeedScale)
                {
                    Status.bScanedAniPlayed = true;
                    Wgt.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
                    Wgt.PlayScanedAnim();
                }else{
                    Wgt.SetVisibility(ESlateVisibility::Collapsed);
                }
            }        
        }
    }

    UFUNCTION()
    void UpdateScanWidgetAnim()
    {
        double ElapsedTime = GetWorld().GetTimeSeconds() - ScanAnimStartTime;
        if (ElapsedTime > 3) return;

        double AnimLength = AnimsScanning.GetEndTime() - AnimsScanning.GetStartTime();
        double ActivePct = ElapsedTime / AnimLength;

        for (auto& MainTaskItem : MapDetailsWnd.MainTaskItemCache)
        {
            auto TaskGuid = MainTaskItem.GetKey();
            if (Info.POIStatusMap.Contains(TaskGuid))
            {
                UpdatePOIItem(TaskGuid, MainTaskItem.GetValue(), ActivePct);
            }
        }

        for (auto BranchTaskItem : MapDetailsWnd.BranchTaskItemCache)
        {
            auto TaskGuid = BranchTaskItem.GetKey();
            if (Info.POIStatusMap.Contains(TaskGuid))
            {
                UpdatePOIItem(TaskGuid, BranchTaskItem.GetValue(), ActivePct);
            }
        }
    }

    UFUNCTION()
    void PostTick()
    {
        UpdateScanWidgetAnim();
    }
}