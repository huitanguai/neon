const float WidgetOffsetX = 50;
const float WidgetOffsetY = 50;

struct FItemHoverTipsFrameData
{
    // 一个数组存ItemTipDetails
    TArray<FItemTipsDetailsData> ItemTipDetailsArr;

    int32 ItemCfgID;

    int32 ItemNum = 1;

    bool bIgnornWQ = false;
}

struct FUnlockItemHoverTipsFrameData
{
    // 一个数组存ItemTipDetails
    TArray<FItemUnlockDetailsData> ItemUnlockDetailsArr;

    FText CustomTitle;
    FText CustomDesc;
}

class UCommonHoverTipsFrame : UWndBase
{
    private UEquipmentCommonInfo WBP_Equipment_CommonInfo;
    private UItemTip WBP_HUDBag_ItemInfo;

    // TODO: 任务类型的悬停UI
    private UUMGExtUserWidget WBP_Home_TaskHoverInfo;

    private UOverlay Content;

    private const FName _TickTag_UpdateWidgetPos = n"UpdateByMousePos";

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        WBP_Home_TaskHoverInfo = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBP_Home_TaskHoverInfo"));
        Content = Cast<UOverlay>(UMGWidget.FindChildWidget(n"Content"));

        // 先找到子控件对象
        UUMGExtUserWidget Equipment_CommonInfo_Widget = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBP_Equipment_CommonInfo"));
        if (Equipment_CommonInfo_Widget != nullptr)
        {
            // 在这个已存在的子控件上创建窗口对象
            WBP_Equipment_CommonInfo = Cast<UEquipmentCommonInfo>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(UEquipmentCommonInfo.Get(), Equipment_CommonInfo_Widget));
        }

        UUMGExtUserWidget HUDBag_ItemInfo_Widget = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBP_HUDBag_ItemInfo"));
        if (HUDBag_ItemInfo_Widget != nullptr)
        {
            WBP_HUDBag_ItemInfo = Cast<UItemTip>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(UItemTip.Get(), HUDBag_ItemInfo_Widget));
        }

        SetDefaultShowVisibility(ESlateVisibility::HitTestInvisible); // 此界面不可交互
        SetCanAutoActivateWidgetOnWndShow(false);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        auto ThisWndData = Cast<UHoverTipsFrameWndData>(WndData);
        if(ThisWndData != nullptr)
        {
            if(ThisWndData.bUseCustomHoverTipsFrameData)
            {
                SetData(ThisWndData.CustomHoverTipsFrameData);
            }
            else
            {
                SetData(ThisWndData.HoverTipsFrameData);
            }
        }

        auto TickMgr = GetOrCreateTickContainer();
        TickMgr.UnRegisterTick(_TickTag_UpdateWidgetPos);
        TickMgr.RegisterTick(_TickTag_UpdateWidgetPos, 0, FOnCommonTickFired(this, n"_UpdateWidgetPosByMouse"));

        //立即更新一次位置
        _UpdateWidgetPosByMouse(0);
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        GetOrCreateTickContainer().UnRegisterTick(_TickTag_UpdateWidgetPos);

        WBP_Home_TaskHoverInfo.SetVisibility(ESlateVisibility::Collapsed);
        WBP_Equipment_CommonInfo.Hide();
        WBP_HUDBag_ItemInfo.Hide();
    }

    UFUNCTION()
    private void _UpdateWidgetPosByMouse(float32 DeltaSec)
    {
        FVector2D MousePos = WidgetLayout::GetMousePositionOnViewport();
        float ViewportScale = WidgetLayout::GetViewportScale();
        FVector2D ViewportSize = WidgetLayout::GetViewportSize() / ViewportScale;
    
        UCanvasPanelSlot HoverTipsSlot = WidgetLayout::SlotAsCanvasSlot(Content);
        
        const FVector2D HoverTipsSize = Content.GetDesiredSize();
        HoverTipsSlot.SetSize(HoverTipsSize);

        // 鼠标偏移，避免 tips 盖住鼠标点，根据 DPI 缩放调整偏移量
        FVector2D ScaledOffset = FVector2D(WidgetOffsetX, WidgetOffsetY);
        FVector2D DesiredPos = MousePos + ScaledOffset;
        FVector2D ClampedPos = ViewUtil::GetClampedWidgetPosition(ViewportSize, HoverTipsSize, DesiredPos);

        HoverTipsSlot.SetPosition(ClampedPos);
    }

    void SetData(FItemHoverTipsFrameData TipData)
    {
        FTableCfg_Item ItemData = DTConfigUtil::GetItemCfgByID(TipData.ItemCfgID);
        if(!CheckItemDataValid(ItemData))
        {
            Log("UCommonHoverTipsFrame::SetData InData is null");
            return;
        }

        switch(ItemData.ItemType)
        {
            case EItemType::Weapon:
            {
                if(IsValid(WBP_HUDBag_ItemInfo))
                {
                    WBP_HUDBag_ItemInfo.Show();
                    WBP_HUDBag_ItemInfo.SetDataByItemInfo(TipData);
                }
                break;
            }
            case EItemType::CureHp:
            {
                if(IsValid(WBP_HUDBag_ItemInfo))
                {
                    WBP_HUDBag_ItemInfo.Show();
                    WBP_HUDBag_ItemInfo.SetDataByItemInfo(TipData);
                }
                break;
            }
            case EItemType::Supply:
            {
                if(IsValid(WBP_HUDBag_ItemInfo))
                {
                    WBP_HUDBag_ItemInfo.Show();
                    WBP_HUDBag_ItemInfo.SetDataByItemInfo(TipData);
                }
                break;
            }
            case EItemType::Currency:
            {
                if(IsValid(WBP_HUDBag_ItemInfo))
                {
                    WBP_HUDBag_ItemInfo.Show();
                    WBP_HUDBag_ItemInfo.SetDataByItemInfo(TipData);
                }
                break;
            }
            case EItemType::Character:
            {
                if(IsValid(WBP_Equipment_CommonInfo))
                {                
                    WBP_Equipment_CommonInfo.Show();
                    WBP_Equipment_CommonInfo.SetNameText(ItemData.Name);
                    WBP_Equipment_CommonInfo.SetInfoText(ItemData.DetailedDesc);
                }
                break;
            }
            // TODO: Task类型的悬停
            
            default:
            {
                Log("UCommonHoverTipsFrame::SetData No matching ItemType");
                break;
            } 
        
        }
    }

    void SetData(FUnlockItemHoverTipsFrameData TipData)
    {
        if(IsValid(WBP_Equipment_CommonInfo))
        {
            WBP_Equipment_CommonInfo.Show();
            WBP_Equipment_CommonInfo.SetData(TipData);
        }
        else
        {
            Log("UCommonHoverTipsFrame::SetData CustomInfo widget invalid");
        }
    }

    private bool CheckItemDataValid(FTableCfg_Item TipData)
    {
        return TipData.ID > 0;
    }

}