class UNeonLargeMapPanelWnd : UWndBase
{
    
    UNeonLargeMapDetailsWnd LargeMapDetailsWnd;
    UResurrectionWnd ResurrectionWnd;

    UNeonLargeMapPanel LargeMapPanelWidget;

    TWeakObjectPtr<ANeonLargeMap> MapActor;

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        LargeMapPanelWidget = Cast<UNeonLargeMapPanel>(UMGWidget);

        auto UIMgr = UNeonClientSysMgr::Get().UIMgr;
        if(LargeMapPanelWidget != nullptr && UIMgr != nullptr)
        {
            if(LargeMapPanelWidget.WBP_Map_MapDetails != nullptr)
            {
                LargeMapDetailsWnd = Cast<UNeonLargeMapDetailsWnd>(UIMgr.CreateWndFromChildUserWidget(UNeonLargeMapDetailsWnd.Get(), LargeMapPanelWidget.WBP_Map_MapDetails));
            }
            if(LargeMapPanelWidget.WBP_HUD_Resurrection != nullptr)
            {
                ResurrectionWnd = Cast<UResurrectionWnd>(UIMgr.CreateWndFromChildUserWidget(UResurrectionWnd.Get(), LargeMapPanelWidget.WBP_HUD_Resurrection));
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        if(MapActor.IsValid())
        {
            return;
        }
        else
        {
            TArray<AActor> Actors;
            Gameplay::GetAllActorsOfClass(ANeonLargeMap,Actors);
            if(Actors.Num()>0)
            {
                MapActor = Cast<ANeonLargeMap>(Actors[0]);
            }
        }

    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        if(MapActor.IsValid())
        {
            MapActor.Get().StopCapture();
        }

        if(LargeMapDetailsWnd != nullptr)
        {
            LargeMapDetailsWnd.Hide();
        }
        if(ResurrectionWnd != nullptr)
        {
            ResurrectionWnd.Hide();
        }
    }

    void SetCurrentMapWidgetState(bool bLargeMap)
    {
        //根据当前数据状态显示对应的UI
        if(bLargeMap && LargeMapDetailsWnd != nullptr)
        {
            LargeMapDetailsWnd.Show();
        }
        else if(!bLargeMap && ResurrectionWnd != nullptr)
        {
            ResurrectionWnd.Show();
        }
    }

}