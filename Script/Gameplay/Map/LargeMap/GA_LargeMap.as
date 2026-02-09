class UGA_LargeMap : UNeonGameplayAbility
{

    ALyraCharacter OwnerCharacter;

    UFUNCTION(BlueprintOverride)
    void ActivateAbility()
    {
        OwnerCharacter = Cast<ALyraCharacter>(GetOwningActorFromActorInfo());
        if(OwnerCharacter.IsValid_() && Neon::IsClientOrStandalone(OwnerCharacter))
        {
            FOnFinishAsyncCreateAndShowGameMainWnd WndCallback;
            WndCallback.BindUFunction(this, n"OnLargeMapPanelWndCreated");
            ViewUtil::ShowWndBack(GameMainWndName::LargeMapPanel, WndCallback);
            SetLargeMapState(true);
        }
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"GA_LargeMap ActivateAbility");
    }

    UFUNCTION(BlueprintOverride)
    void OnEndAbility(bool bWasCancelled)
    {
        if(OwnerCharacter.IsValid_() && Neon::IsClientOrStandalone(OwnerCharacter))
        {
            ViewUtil::HideWnd(GameMainWndName::LargeMapPanel);
            SetLargeMapState(false);
        }
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"GA_LargeMap EndAbility");
    }

    void SetLargeMapState(bool bOpen)
    {
        TArray<AActor> Actors;
        Gameplay::GetAllActorsOfClass(ANeonLargeMap,Actors);
        if(Actors.Num()>0)
        {
            ANeonLargeMap Map = Cast<ANeonLargeMap>(Actors[0]);
            if(Map == nullptr)
            {
                UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"GA_LargeMap Not Found BP_LargeMap in Level");
            }
            else
            {
                if(bOpen)
                {
                    Map.StartCapture(ENeonLargeMapRenderActorType::LargeMap);
                }
                else
                {
                    Map.StopCapture();
                }
            }
        }
    }


    UFUNCTION()
    void OnLargeMapPanelWndCreated(UWndBase NewWndObject)
    {
        UE_LOG(n"LogNeonMap",ELogVerbosity::Log,"GA_LargeMap OnLargeMapPanelWndCreated");
        UNeonLargeMapPanelWnd LargeMapPanelWnd = Cast<UNeonLargeMapPanelWnd>(NewWndObject);
        if(LargeMapPanelWnd != nullptr)
        {
            LargeMapPanelWnd.Show();
            LargeMapPanelWnd.SetCurrentMapWidgetState(true);
        }
    }
    
}