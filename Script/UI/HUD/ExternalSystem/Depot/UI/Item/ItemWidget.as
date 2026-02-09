event void FOnItemWidgetSelectEvent(UItemWidget Item, int32 Index);


class UItemWidget : UItemWidgetBase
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
    UCommonTextBlock TxtItemName;

    UPROPERTY(BindWidget)
    UImage ImgIconPrice;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtItemNum;

    UPROPERTY(BindWidget)
    private UCanvasPanel FramePercentage;

    UPROPERTY(BindWidget)
    private UCommonTextBlock TxtPercentage;

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameDecoLeft;

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameDecoNor;

    UPROPERTY(BindWidget)
    private UCanvasPanel FrameDecoRight;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameSelect;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameNotSale;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimSelect; // 目前出售使用

    UItem CurrentItemData;

    int32 HoveredIndex = -1;

    bool bOnHoverd = false;

    int32 Index;

    bool bWaitShowSimpleTip = false;
    int64 ShowSimpleTipTime = 0;

    FOnItemWidgetSelectEvent OnItemSelectEvent;

    bool bIsShowSellPrice = true;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        BtnItem.OnClicked.AddUFunction(this, n"OnBtnItemClick");

        FramePercentage.SetVisibility(ESlateVisibility::Collapsed);
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        BtnItem.OnClicked.Unbind(this, n"OnBtnItemClick");
        OnItemSelectEvent.Clear();
    }
    
    void SetData(UItem ItemData)
    {
        if(!IsValid(ItemData))
        {
            Log("UItemWidget::SetData ItemData is null");
            return;
        }

        CurrentItemData = ItemData;
        Index = ItemData.ItemPos;
        if(CheckItemDataValid())
        {
            
            ShowItem();
            return;
        }

        //无数据显示格子
        OnlyShowGrid();
    } 

    bool CheckItemDataValid()
    {
        return CurrentItemData.ItemCfgId > 0 && CurrentItemData.ItemNum > 0;
    }

    void ShowItem()
    {
        ViewUtil::SetActive(BtnItem, true, true);
        //物品图标
        SetItemImgIcon();
        SetItemImgShadow();
        SetItemSellItemIcon();

        //物品类型图标    
        SetItemImgType();

        //品质图标
        SetItemQuality();

        SetItemName();
        SetItemCount();

        SetItemSelectSellVisible(false);

        SetItemNotSaleVisible(false);

        _SetShowDuarityPercent(CurrentItemData.CurDurability, CurrentItemData.GetMaxDurability());

        SetShowSellPrice(false);
    }

    void OnlyShowGrid()
    {
        ViewUtil::SetActive(BtnItem, false);
        SetItemSelectSellVisible(false);
        SetItemNotSaleVisible(false);
        SetShowSellPrice(false);
        if(ImgItemBg !=nullptr)
        {
            WidgetFunc::SetImageBrushByUIResID(ImgItemBg, FName("item_box_default"));
        }
    }

// #region 物品显示设置
    //物品图标
    void SetItemImgIcon()
    {
        if(CurrentItemData != nullptr && ImgItemIcon !=nullptr)
        {
            FName UIResID = CurrentItemData.GetItemSmallIcon();
            WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, UIResID, true);
        }
    }

    void SetItemSellItemIcon()
    {
        if(CurrentItemData != nullptr && ImgIconPrice !=nullptr)
        {
            FName UIResID =  DTConfigUtil::GetItemCfgByID(DTConfigUtil::CommonMoneyItemCfgID).SilhouetteIcon;
            WidgetFunc::SetImageBrushByUIResID(ImgIconPrice, UIResID, false);
        }
    }

    //物品阴影
    void SetItemImgShadow()
    {
        if(CurrentItemData != nullptr && ImgItemShadow !=nullptr)
        {
            FName UIResID = CurrentItemData.GetItemSmallIcon();
            WidgetFunc::SetImageBrushByUIResID(ImgItemShadow, UIResID, true);
        }   
    }

    //物品类型
    void SetItemImgType()
    {
        if(CurrentItemData != nullptr && ImgIconType !=nullptr)
        {
            UNeonDepotDataSubsystem DepotDataMgr = UNeonClientSysMgr::Get().NeonDepotSys;
            EItemType ItemType = CurrentItemData.GetItemType();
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
        if(CurrentItemData != nullptr && ImgItemBg !=nullptr)
        {
            EItemQuality ItemQuality = CurrentItemData.GetItemQuality();
            FName UIResID = ItemQaulityUtils::GetIconResIDByItemQuality(ItemQuality);
            WidgetFunc::SetImageBrushByUIResID(ImgItemBg, UIResID);         
        }   
    }

    //物品名称
    void SetItemName()
    {
        if(TxtItemName != nullptr && CurrentItemData !=nullptr)
        {
            TxtItemName.SetText(CurrentItemData.GetItemName());
        }   
    }

    void SetItemNameColor(FLinearColor InColor)
    {
        if(TxtItemName !=nullptr)
        {
            TxtItemName.SetColorAndOpacity(InColor);
        }
    }

    //物品堆叠数量
    void SetItemCount()
    {
        if(TxtItemNum !=nullptr && CurrentItemData !=nullptr)
        {
            ViewUtil::SetActive(TxtItemNum, true);
            FString NumStr = FString::Format("{0}", CurrentItemData.GetItemNum());
            TxtItemNum.SetText(FText::FromString(NumStr));
        }
    }

    void SetItemCountColor(FLinearColor InColor)
    {
        if(TxtItemNum !=nullptr)
        {
            TxtItemNum.SetColorAndOpacity(InColor);
        }
    }

    // 设置显示出售价格
    void SetItemSellPrice()
    {
        if(TxtItemNum !=nullptr)
        {
            ViewUtil::SetActive(TxtItemNum, true);
            FString NumStr = FString::Format("{0}", CurrentItemData.GetItemNum() * CurrentItemData.GetItemSellPrice());
            TxtItemNum.SetText(FText::FromString(NumStr));
        }
    }

    //物品选中状态
    void SetItemSelect(bool bIsSelected)
    {
        ViewUtil::SetActive(FrameSelect, bIsSelected);
    }

    //物品是否可出售
    void SetItemNotSaleVisible(const bool bIsShow)
    {
        ViewUtil::SetActive(FrameNotSale, bIsShow);
    }

    void SetItemSelectSellVisible(const bool bIsShow)
    {
        SetItemSelect(bIsShow);
        if(bIsShow)
        {
            PlayAnimation(AnimSelect, 0, 1);
        }
        else
        {
            PlayAnimationReverse(AnimSelect);
        }
    }

    void SetShowSellPrice(bool bShowSell)
    {
        if(bIsShowSellPrice == bShowSell) return;
       
        bIsShowSellPrice = bShowSell;
        if(bShowSell)
        {
            SetItemSellPrice();
        }
        else
        {
            SetItemCount();
        }
        ViewUtil::SetActive(ImgIconPrice, bShowSell);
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
        FText TxtDesc = CurrentItemData.GetItemBriefDesc();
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
        bWaitShowSimpleTip = true;
        ShowSimpleTipTime = TaskUtil::GetServerMillTime();
    }

    UFUNCTION(BlueprintOverride)
    FEventReply OnMouseMove(FGeometry MyGeometry, FPointerEvent MouseEvent)
    {
        FEventReply EventData;

        if(bWaitShowSimpleTip)
        {
            int64 Curime = TaskUtil::GetServerMillTime();
            if(Curime > ShowSimpleTipTime + 500)
            {
                bool bIsShowItemTip = ViewUtil::IsShow("CommonHoverTip");
                if(!bIsShowItemTip && CurrentItemData != nullptr)
                {
                    // FCommonHoverTipData TipData;
                    // TipData.UIResID = ClientGameUitls::GetMoneyIconResID(EMoneyType::Common);
                    // TipData.TxtContent = StringUtil::FormatInt(CurrentItemData.GetItemBaseCoinValue() * CurrentItemData.GetItemNum());
                    // ClientGameUitls::ShowCommonHoverTips(TipData);
                    FItemHoverTipsFrameData TipData;
                    TipData.ItemCfgID = CurrentItemData.ItemCfgId;
                    TipData.ItemNum = CurrentItemData.GetItemNum();
                    FItemTipsDetailsData DetailsData01;
                    DetailsData01.DetailsType = EItemTipsDetailsType::Currency;
                    DetailsData01.DetailsNum = StringUtil::FormatInt(DTConfigUtil::GetItemCfgByID(TipData.ItemCfgID).BaseCoinValue);
                    TipData.ItemTipDetailsArr.Add(DetailsData01);

                    auto DetailsArr = ItemCommonUtils::BuildWeaponDetails(TipData.ItemCfgID);
                    for(auto& DetailData : DetailsArr)
                    {
                        TipData.ItemTipDetailsArr.Add(DetailData);
                    }

                    ClientGameUitls::ShowCommonHoverTipsFrame(TipData);
                    bWaitShowSimpleTip = false;
                }
            }
        }

        return EventData;
    }

    UFUNCTION(BlueprintOverride)
    void OnMouseLeave(FPointerEvent MouseEvent)
    {
        Log(f"DepotItem OnMouseLeave{Index}");
        bWaitShowSimpleTip = false;
        ShowSimpleTipTime = 0;
        ClientGameUitls::HideCommonHoverTipsFrame();
    }

    private void _SetShowDuarityPercent(int32 CurDur, int32 MaxDur)
	{
		auto bShowDur = MaxDur > 0 && CurDur < MaxDur;
		FramePercentage.SetVisibility(bShowDur ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);

		if(bShowDur)
		{
			int32 Percent = Math::IntegerDivisionTrunc(100 * CurDur , MaxDur);
			TxtPercentage.SetText(FText::FromString(FString::Format("{0}%", Percent)));
		}
	}

    void SetDecorateTag(int32 DecoTag)
	{
		FrameDecoLeft.SetVisibility(DecoTag < 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		FrameDecoNor.SetVisibility(DecoTag <= 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		FrameDecoRight.SetVisibility(DecoTag > 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);

        
	}
}
