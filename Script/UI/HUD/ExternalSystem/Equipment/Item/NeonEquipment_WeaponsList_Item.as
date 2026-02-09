event void FOnWeaponItemWidgetSelectEvent(UNeonEquipment_WeaponsList_Item Item, int32 Index);

class UNeonEquipment_WeaponsList_Item :  UUserWidget
{

//region REGION 控件绑定
    UPROPERTY(BindWidget)
    UButton BtnItem;

    UPROPERTY(BindWidget)
    UCanvasPanel FrameSelect;

    UPROPERTY(BindWidget)
    UImage ImgItemIcon;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtItemName;// 物品名称

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtMaxMagazine; // 最大弹匣数量

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtDifference; //差异提示(子弹穿甲等级)

    UPROPERTY(BindWidget)
    UCanvasPanel FrameDifference;

    UPROPERTY(BindWidget)
    UHorizontalBox HBoxPrice;

    UPROPERTY(BindWidget)
    UImage ImgIconPrice;

    UPROPERTY(BindWidget)
    UCommonTextBlock TxtPrice;

    UPROPERTY(BindWidget)
    UBorder BorderQuality;  // 品质边框

    UPROPERTY(BindWidget)
    UImage ImgQualitySelect; // 品质边框（选中）
//endregion REGION 控件绑定

//region REGION 变量
    int32 ItemIndex = -1;
    int32 ItemPrice = -1;
    int32 ItemCfgID = -1;
    int32 ItemGoodsID = -1;
    bool bIsStoreItem = false;
    FTableCfg_Item CurrentItemData = FTableCfg_Item();

    FSlateColor TxtPriceOriginColor;
    bool bInitPriceColor = false;

    FOnWeaponItemWidgetSelectEvent OnWeaponItemSelectEvent;
    UShopDataSystem ShopMgr = nullptr;
    UNeonDepotDataSubsystem DepotMgr = nullptr;
//endregion REGION 变量

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        BtnItem.OnClicked.AddUFunction(this, n"OnBtnItemClick");
        BtnItem.OnHovered.AddUFunction(this, n"OnBtnItemHovered");
        BtnItem.OnUnhovered.AddUFunction(this, n"OnBtnItemUnhovered");

        UNeonClientSysMgr ClientMgr = UNeonClientSysMgr::Get();
        ShopMgr = ClientMgr.ShopDataSys;
        if(!IsValid(ShopMgr))
        {
            Log("UNeonShopItemWidget::Construct ShopMgr is null");
        }

        DepotMgr = ClientMgr.NeonDepotSys;
        if(!IsValid(DepotMgr))
        {
            Log("UNeonShopItemWidget::Construct DepotMgr is null");
        }

        UNeonClientSysMgr::Get().UIDataObserveSys.AddListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this, n"OnMoneyDataChanged");

    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        BtnItem.OnClicked.Unbind(this, n"OnBtnItemClick");
        BtnItem.OnHovered.Unbind(this, n"OnBtnItemHovered");
        BtnItem.OnUnhovered.Unbind(this, n"OnBtnItemUnhovered");
        UNeonClientSysMgr::Get().UIDataObserveSys.RemoveListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this);
    }

    UFUNCTION()
    void OnMoneyDataChanged(int32 IntMoneyType, int32 CurMoneyCnt)
    {
        SetItemPrice();
    }

    /** 物品点击 */
    UFUNCTION()
    private void OnBtnItemClick()
    {
        Log("UNeonShopItem::OnBtnItemClick");
        if(ItemIndex >= 0)
        {
            SetItemSelect(true);
            // BorderQuality.SetVisibility(ESlateVisibility::Collapsed);
            OnWeaponItemSelectEvent.Broadcast(this,ItemIndex);
        }
    }

    /** 物品悬停 */
    UFUNCTION()
    private void OnBtnItemHovered()
    {
        Log("UNeonShopItem::OnBtnItemHovered");
        if(CheckItemDataValid())
        {
            FItemHoverTipsFrameData HoverTipData;
            HoverTipData.ItemCfgID = CurrentItemData.ID;

            auto DetailsArr = ItemCommonUtils::BuildWeaponDetails(CurrentItemData.ID);
            for(auto& DetailData : DetailsArr)
            {
                HoverTipData.ItemTipDetailsArr.Add(DetailData);
            }
            ClientGameUitls::ShowCommonHoverTipsFrame(HoverTipData);
        }
        else
        {
            Log("UNeonShopItem::OnBtnItemHovered ItemData is invalid");
        }

    }

    /** 物品取消悬停 */
    UFUNCTION()
    private void OnBtnItemUnhovered()
    {
        Log("UNeonShopItem::OnBtnItemUnhovered");
        ClientGameUitls::HideCommonHoverTipsFrame();
    }

    void SetItemIndex(int32 Index)
    {
        ItemIndex = Index;
    }

    void SetDataByItemGoodsID(int32 InItemGoodsID)
    {
        if(InItemGoodsID <= 0)
        {
            Log("UNeonEquipment_WeaponsList_Item::SetDataByItemGoodsID ItemGoodsID is invalid");
            return;
        }

        bIsStoreItem = true;
        ItemGoodsID = InItemGoodsID;

        ItemCfgID = ShopMgr.GetItemIDByGoodsID(ItemGoodsID);
        if(ItemCfgID <= 0)
        {
            Log("UNeonEquipment_WeaponsList_Item::SetDataByItemGoodsID ItemCfgID is invalid");
            return;
        }

        CurrentItemData = DTConfigUtil::GetItemCfgByID(ItemCfgID);
        ItemPrice = DTConfigUtil::GetShopItemCfgByGoodsID(InItemGoodsID).Price;
        if(CheckItemDataValid())
        {
            ShowItem();
            return;
        }
        //无数据显示格子
        OnlyShowGrid();
    }


    void SetDataByItemCfgID(int32 InItemCfgID)
    {
        if(InItemCfgID <= 0)
        {
            Log("UNeonEquipment_WeaponsList_Item::SetDataByItemCfgID ItemCfgID is invalid");
            return;
        }

        bIsStoreItem = false;
        ItemCfgID = InItemCfgID;
        CurrentItemData = DTConfigUtil::GetItemCfgByID(ItemCfgID);
        if(CheckItemDataValid())
        {
            ShowItem();
            return;
        }
        //无数据显示格子
        OnlyShowGrid();
    }

    private bool CheckItemDataValid()
    {
        return CurrentItemData.ID > 0;
    }

    void ShowItem()
    {
        ViewUtil::SetActive(BtnItem, true, true);
        //物品图标
        SetItemImgIcon();
        SetItemName();
        SetMaxMagazine();
        SetItemPrice();
        SetQualityColor();
        SetPenetrationLevel();
        // BorderQuality.SetVisibility(ESlateVisibility::SelfHitTestInvisible);

        SetItemSelect(false);
    }

    void OnlyShowGrid()
    {
        ViewUtil::SetActive(BtnItem, false);
        SetItemSelect(false);
    }
//#region 物品显示设置

    //物品图标
    void SetItemImgIcon()
    {
        if(ImgItemIcon !=nullptr)
        {
            FName UIResID = CurrentItemData.SmallIcon;
            WidgetFunc::SetImageBrushByUIResID(ImgItemIcon, UIResID, true);
        }
    }


    //物品名称
    void SetItemName()
    {
        if(TxtItemName != nullptr)
        {
            TxtItemName.SetText(CurrentItemData.Name);
        }   
    }

    //最大弹匣数量
    void SetMaxMagazine()
    {
        if(TxtMaxMagazine != nullptr)
        {
            int WeaponID = CurrentItemData.ID;
            int MaxMagazine = DTConfigUtil::GetWeaponCfgByID(WeaponID).MagazineSize;
            // FText MaxMagazineText = NeonL10N::GetCodeText("MagazineSize");
            // FString MaxMagazineTextStr = Text::Conv_TextToString(MaxMagazineText);
            TxtMaxMagazine.SetText(FText::FromString(FString::Format("{0}",MaxMagazine)));
        }
    }

    // 子弹穿甲等级
    void SetPenetrationLevel()
    {
        if(TxtDifference != nullptr)
        {
            int WeaponID = CurrentItemData.ID;
            int PenetrationLevel = DTConfigUtil::GetWeaponCfgByID(WeaponID).PenetrationLevel;
            ViewUtil::SetActive(FrameDifference, PenetrationLevel > 0);
            TxtDifference.SetText(FText::FromString(FString::Format("{0}",PenetrationLevel)));
        }
    }

    void SetQualityColor()
    {
        if(ImgQualitySelect != nullptr)
        {
            FLinearColor ItemQuality = BagUtil::GetItemQuality(CurrentItemData.Quality,1);
            ImgQualitySelect.SetColorAndOpacity(ItemQuality);
            BorderQuality.SetContentColorAndOpacity(ItemQuality);
        }
    }

    void SetItemPrice()
    {
        if(!bIsStoreItem)
        {
            HBoxPrice.SetVisibility(ESlateVisibility::Collapsed);
            return;
        }
        else
        {
            if(!bInitPriceColor && IsValid(TxtPrice))
            {
                TxtPriceOriginColor = TxtPrice.ColorAndOpacity;
                bInitPriceColor = true;
            }
            HBoxPrice.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
            if(TxtPrice !=nullptr)
            {
                auto MoneyCount = ClientGameUitls::GetMoneyCount(EMoneyType::Common);
                if(MoneyCount >= ItemPrice)
                {
                    TxtPrice.SetColorAndOpacity(TxtPriceOriginColor);
                }
                else
                {
                    FLinearColor WarringColor = DTConfigUtil::GetLinearColorByName(n"WarningColor");
                    TxtPrice.SetColorAndOpacity(FSlateColor(WarringColor));
                }

                TxtPrice.SetText(FText::FromString(FString::Format("{0}", ItemPrice)));
            }
        }


    }

    //物品选中状态
    void SetItemSelect(bool bIsSelected)
    {
         ViewUtil::SetActive(FrameSelect, bIsSelected);
         ViewUtil::SetActive(BorderQuality, !bIsSelected);
         ViewUtil::SetActive(ImgQualitySelect, bIsSelected);
    }

};