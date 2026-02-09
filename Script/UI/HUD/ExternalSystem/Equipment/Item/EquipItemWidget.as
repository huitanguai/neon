event void FOnEquipItemWidgetSelectEvent(UEquipItemWidget Item, int32 Index);


class UEquipItemWidget : UItemWidgetBase
{
    UPROPERTY(BindWidget)
    UButton BtnItem;

    UPROPERTY(BindWidget)
    UImage ImgItemBg;//品质

    UPROPERTY(BindWidget)
    UImage ImgItemShadow;

    UPROPERTY(BindWidget)
    UImage ImgItemIcon;

    UPROPERTY(BindWidget)
    UImage ImgIconType;

    UPROPERTY(BindWidget)
    URichTextBox TxtItemName;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtItemNum;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameSelect;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameBuyTips;

    FLocalItem CurrentItemData;

    FTableCfg_Item ItemConfig;

    int32 HoveredIndex = -1;

    bool bOnHoverd = false;

    int32 Index;

    bool bWaitShowSimpleTip = false;
    int64 ShowSimpleTipTime = 0;

    FOnEquipItemWidgetSelectEvent OnItemSelectEvent;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        BtnItem.OnClicked.AddUFunction(this, n"OnBtnItemClick");
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        BtnItem.OnClicked.Unbind(this, n"OnBtnItemClick");
    }
    
    void SetData(FLocalItem ItemData)
    {
        CurrentItemData = ItemData;
        Index = ItemData.Pos;
        if(CheckItemDataValid())
        {
            ItemConfig = DTConfigUtil::GetItemCfgByID(CurrentItemData.ItemId);
            ShowItem();
            return;
        }

        //无数据显示格子
        OnlyShowGrid();
    } 

    bool CheckItemDataValid()
    {
        return CurrentItemData.ItemId > 0 && CurrentItemData.ItemNum > 0;
    }

    void ShowItem()
    {
        ViewUtil::SetActive(BtnItem, true, true);
        //物品图标
        SetItemImgIcon();

        //物品类型图标    
        SetItemImgType();

        //品质图标
        SetItemQuality();

        SetItemName();
        SetItemCount();

        SetItemSelect(false);

        SetItemBuyTips(CurrentItemData.bHasPreBuy);
    }

    void OnlyShowGrid()
    {
        ViewUtil::SetActive(BtnItem, false);
        SetItemSelect(false);
        SetItemBuyTips(false);
    }

// #region 物品显示设置
    //物品图标
    void SetItemImgIcon()
    {
        if(CurrentItemData.ItemId > 0)
        {
            FName UIResID = ItemConfig.SmallIcon;
            if(ImgItemIcon !=nullptr)
            {
                WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, UIResID, true);
            }

            if(ImgItemShadow !=nullptr)
            {
                WidgetFunc::SetImageBrushByUIResID(ImgItemShadow, UIResID, true);
            }
        }
    }

    //物品类型
    void SetItemImgType()
    {
        if(CurrentItemData.ItemId > 0 && ImgIconType !=nullptr)
        {
            UNeonDepotDataSubsystem DepotDataMgr = UNeonClientSysMgr::Get().NeonDepotSys;
            EItemType ItemType = ItemConfig.ItemType;
            FName UIResID = BagUtil::GetItemTypeIcon(ItemType);
            WidgetFunc::SetImageBrushByUIResID(ImgIconType, UIResID);
        }   
    }

    //物品品质
    void SetItemQuality()
    {
        SetItemImgBg();
    }

    void SetItemImgBg()
    {
        if(CurrentItemData.ItemId > 0 && ImgItemBg !=nullptr)
        {
            EItemQuality ItemQuality = ItemConfig.Quality;
            FName UIResID = ItemQaulityUtils::GetIconResIDByItemQuality(ItemQuality);
            WidgetFunc::SetImageBrushByUIResID(ImgItemBg, UIResID);         
        }   
    }

    //物品名称
    void SetItemName()
    {
        if(CurrentItemData.ItemId > 0 && TxtItemName != nullptr)
        {
            FText ItemName = ItemConfig.Name;
            TxtItemName.SetText(ItemName);
        }   
    }

    //物品堆叠数量
    void SetItemCount()
    {
        if(CurrentItemData.ItemId > 0 && TxtItemNum !=nullptr)
        {
            ViewUtil::SetActive(TxtItemNum, true);
            TxtItemNum.SetText(FText::FromString(f"{CurrentItemData.ItemNum}"));
        }
    }

    void SetItemCountColor(FLinearColor InColor)
    {
        if(TxtItemNum !=nullptr)
        {
            TxtItemNum.SetColorAndOpacity(InColor);
        }
    }

    //物品选中状态
    void SetItemSelect(bool bIsSelected)
    {
        ViewUtil::SetActive(FrameSelect, bIsSelected);
    }

    //物品预购标识
    void SetItemBuyTips(bool bShowBuyTips)
    {
        ViewUtil::SetActive(FrameBuyTips, bShowBuyTips);
    }
//# endregion

    UFUNCTION()
    void OnBtnItemClick()
    {
        Log("ItemWidget OnBtnItemClick");
        OnItemSelectEvent.Broadcast(this, Index);
    }

    UFUNCTION()
    void OnBtnItemHovered()
    {
        FText TxtDesc = ItemConfig.BriefDesc;
        Log(f"ItemWidget OnBtnItemHovered Desc:{TxtDesc}");
    }

    UFUNCTION()
    void OnBtnItemUnHovered()
    {
        Log("ItemWidget OnBtnItemUnHovered");
    }

    UFUNCTION(BlueprintOverride)
    void OnMouseEnter(FGeometry MyGeometry, FPointerEvent MouseEvent)
    {
        Log(f"DepotItem OnMouseEnter{Index}");
        if(CurrentItemData.ItemId == 0 ) return;
        bWaitShowSimpleTip = true;
        ShowSimpleTipTime = TaskUtil::GetServerMillTime();
    }

    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseMove(FGeometry MyGeometry, FPointerEvent MouseEvent)
    {
        FEventReply EventData;
        if(CurrentItemData.ItemId == 0 ) return EventData;

        if(bWaitShowSimpleTip)
        {
            int64 Curime = TaskUtil::GetServerMillTime();
            if(Curime > ShowSimpleTipTime + 500)
            {
                bool bIsShowItemTip = ViewUtil::IsShow("CommonHoverTip");
                if(!bIsShowItemTip && CurrentItemData.ItemId > 0)
                {
                    bWaitShowSimpleTip = false;
                    // FCommonHoverTipData TipData;
                    // TipData.TxtContent = StringUtil::FormatInt(CurrentItemData.GetItemBaseCoinValue() * CurrentItemData.GetItemNum());
                    // TipData.UIResID = ClientGameUitls::GetMoneyIconResID(EMoneyType::Common);
                    // ClientGameUitls::ShowCommonHoverTips(TipData);
                    FItemHoverTipsFrameData TipData;
                    TipData.ItemCfgID = CurrentItemData.ItemId;
                    TipData.ItemNum = CurrentItemData.ItemNum;
                    ClientGameUitls::ShowCommonHoverTipsFrame(TipData);
                }
            }
        }

        return EventData;
    }

    UFUNCTION(BlueprintOverride)
    void OnMouseLeave(FPointerEvent MouseEvent)
    {
        Log(f"DepotItem OnMouseLeave{Index}");
        if(CurrentItemData.ItemId == 0 ) return;
        bWaitShowSimpleTip = false;
        ShowSimpleTipTime = 0;
        ClientGameUitls::HideCommonHoverTipsFrame();
    }
}
