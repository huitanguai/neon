// 通用物品卡片，对应 WBP_Com_WeaponGrid
// 节点：BtnItem, ImgItemBg, ImgItemIcon, TxtItemName, FrameLock, FrameUnlockable, FrameTracking, FrameSelect
event void FOnComWeaponGridItemSelectEvent(int32 GridIndex);

class UComWeaponGridItem : UUserWidget
{
    UPROPERTY(BindWidget)
    private UButton BtnItem;
    UPROPERTY(BindWidget)
    private UImage ImgItemBg;
    UPROPERTY(BindWidget)
    private UImage ImgItemIcon;
    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtItemName;
    UPROPERTY(BindWidget)
    private UCanvasPanel FrameLock;
    UPROPERTY(BindWidget)
    private UCanvasPanel FrameUnlockable;
    UPROPERTY(BindWidget)
    private UCanvasPanel FrameTracking;
    UPROPERTY(BindWidget)
    private UCanvasPanel FrameSelect;

    protected UItem CurrentItemData = nullptr;
    protected int32 ItemCfgID = 0;
    protected FProductionGridItemData CurrentGridItemData;
    protected int32 ItemIndex = -1;
    protected bool bIsSelected = false;

    protected bool bWaitShowSimpleTip = false;
    protected int64 ShowSimpleTipTime = 0;

    protected UNeonProductionSubSystem ProductionSys = nullptr;

    FOnComWeaponGridItemSelectEvent OnItemSelectEvent;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        if(BtnItem.IsValid_())
        {
            BtnItem.OnClicked.AddUFunction(this, n"_OnBtnItemClick");
        }
        auto TrackSys = UNeonClientSysMgr::Get().NeonItemTrackSys;
        if(TrackSys.IsValid_())
        {
            TrackSys.TrackItemChanged.AddUFunction(this, n"_OnTrackItemChanged");
        }
        ProductionSys = UNeonClientSysMgr::Get().NeonProductionSys;
        OnItemSelectEvent.Clear();
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        if(BtnItem.IsValid_())
        {
            BtnItem.OnClicked.Unbind(this, n"_OnBtnItemClick");
        }
        auto TrackSys = UNeonClientSysMgr::Get().NeonItemTrackSys;
        if(TrackSys.IsValid_())
        {
            TrackSys.TrackItemChanged.Unbind(this, n"_OnTrackItemChanged");
        }
        OnItemSelectEvent.Clear();
    }

    UFUNCTION()
    void _OnBtnItemClick()
    {
        if(CurrentGridItemData.bUnlocked)
        {
            OnItemSelectEvent.Broadcast(ItemIndex);    
        }
        else
        {
            if(CurrentGridItemData.bHasBlueprint)
            {
                ProductionSys.RequestCraftUnlockReq(CurrentGridItemData.ItemCfgID);
            }
        }
    }

    void SetData(FProductionGridItemData GridItemData)
    {
        CurrentGridItemData = GridItemData;
        ItemCfgID = GridItemData.ItemCfgID;

        // bHasBlueprint：ItemCompose 的 UnlockItem（图纸）是否已拥有
        bool bHasBlueprint = GridItemData.bHasBlueprint;
        bool bUnlocked = GridItemData.bUnlocked;
        bool bTracked = GridItemData.bIsTracking;

        ViewUtil::SetActive(FrameLock, !bUnlocked && !bHasBlueprint);
        ViewUtil::SetActive(FrameUnlockable, bHasBlueprint && !bUnlocked);
        ViewUtil::SetActive(FrameTracking, bTracked);

        if(ItemCfgID > 0)
        {
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemCfgID);
            if(ItemCfg.ID > 0)
            {
                if(TxtItemName.IsValid_())
                {
                    TxtItemName.SetText(ItemCfg.Name);
                }
                if(ImgItemIcon.IsValid_())
                {
                    WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, ItemCfg.SmallIcon, true);
                }
                if(ImgItemBg.IsValid_())
                {
                    FName BgResID = ItemQaulityUtils::GetIconResIDByItemQuality(ItemCfg.Quality);
                    if(!BgResID.IsNone())
                    {
                        WidgetFunc::SetImageBrushByUIResID(ImgItemBg, BgResID, true);
                    }
                }
            }
        }

        _UpdateSelectState();
    }

    void SetSelectState(bool bSelected)
    {
        if(bIsSelected != bSelected)
        {
            bIsSelected = bSelected;
            _UpdateSelectState();
        }
    }

    void SetItemIndex(int32 InIndex)
    {
        ItemIndex = InIndex;
    }

    int32 GetItemIndex() const
    {
        return ItemIndex;
    }

    int32 GetItemCfgID() const
    {
        return ItemCfgID;
    }

    FProductionGridItemData GetCurrentGridItemData() const
    {
        return CurrentGridItemData;
    }

    private void _UpdateSelectState()
    {
        ViewUtil::SetActive(FrameSelect, bIsSelected);
    }

    UFUNCTION()
    private void _OnTrackItemChanged()
    {
        bool bTracked = false;
        if(ItemCfgID > 0)
        {
            auto TrackSys = UNeonClientSysMgr::Get().NeonItemTrackSys;
            if(TrackSys.IsValid_())
            {
                bTracked = TrackSys.IsTrackedByType(ItemCfgID, ENeonItemTrackSystemType::Craft_Lobby);
            }
        }
        ViewUtil::SetActive(FrameTracking, bTracked);
    }

    UFUNCTION(BlueprintOverride)
    void OnMouseEnter(FGeometry MyGeometry, FPointerEvent MouseEvent)
    {
        if(ItemCfgID == 0)
        {
            return;
        }
        bWaitShowSimpleTip = true;
        ShowSimpleTipTime = TaskUtil::GetServerMillTime();
    }

    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseMove(FGeometry MyGeometry, FPointerEvent MouseEvent)
    {
        FEventReply EventData;
        if(ItemCfgID == 0)
        {
            return EventData;
        }

        if(bWaitShowSimpleTip)
        {
            int64 CurTime = TaskUtil::GetServerMillTime();
            if(CurTime > ShowSimpleTipTime + 500)
            {
                bool bIsShowItemTip = ViewUtil::IsShow("CommonHoverTip");
                if(!bIsShowItemTip && ItemCfgID > 0)
                {
                    bWaitShowSimpleTip = false;
                    FItemHoverTipsFrameData TipData;
                    TipData.ItemCfgID = ItemCfgID;
                    TipData.ItemNum = 1;
                    TipData.bIgnornWQ = true;
                    ClientGameUitls::ShowCommonHoverTipsFrame(TipData);
                }
            }
        }

        return EventData;
    }

    UFUNCTION(BlueprintOverride)
    void OnMouseLeave(FPointerEvent MouseEvent)
    {
        if(ItemCfgID == 0)
        {
            return;
        }
        bWaitShowSimpleTip = false;
        ShowSimpleTipTime = 0;
        ClientGameUitls::HideCommonHoverTipsFrame();
    }
}
