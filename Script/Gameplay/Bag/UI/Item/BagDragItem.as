
class UBagDragItem:UWndBase
{
    UCanvasPanel ContentPanel;
    private UItemSlot WBP_Com_Frame_ItemGrid;

    UBackpackItemEntry ItemEntry;
    EItemFromtype FromType;
    FVector2D DefaultPosition;

    private const FName _TickDrag = n"_TickDrag";

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        ContentPanel = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"ContentPanel"));
        WBP_Com_Frame_ItemGrid = Cast<UItemSlot>(UMGWidget.FindChildWidget(n"WBP_Com_Frame_ItemGrid"));
        UMGWidget.bIsFocusable = true;

        SetCanAutoActivateWidgetOnWndShow(false);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        UBagDragItemWndData ThisWndData = Cast<UBagDragItemWndData>(WndData);
        if(IsValid(ThisWndData))
        {
            SetData(ThisWndData.ItemEntry, ThisWndData.FromType, ThisWndData.DefaultPosition);
        }

        auto TickMgr = GetOrCreateTickContainer();
        TickMgr.UnRegisterTick(_TickDrag);
        TickMgr.RegisterTick(_TickDrag, 0, FOnCommonTickFired(this, n"_UpdateItemPosition"));
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        GetOrCreateTickContainer().UnRegisterTick(_TickDrag);
    }

    void SetData(UBackpackItemEntry M_ItemEntry,EItemFromtype M_FromType, FVector2D M_Position)
    {
        ItemEntry = M_ItemEntry;
        FromType = M_FromType;
        DefaultPosition = M_Position;
        WBP_Com_Frame_ItemGrid.SetData(M_ItemEntry,EItemFromtype::TYPE_OTHER,false);
        _SetDefaultPosition(); 
    }

    private void _SetDefaultPosition()
    {
        float ScreenScale = WidgetLayout::GetViewportScale();
        ViewUtil::SetPosition(ContentPanel,DefaultPosition / ScreenScale);
    }

    UFUNCTION()
    private void _UpdateItemPosition(float32 DeltaSec)
    {
        float ScreenScale = WidgetLayout::GetViewportScale();
        ViewUtil::SetPosition(ContentPanel, BagUtil::GetMousePosition() / ScreenScale);
    }    
}