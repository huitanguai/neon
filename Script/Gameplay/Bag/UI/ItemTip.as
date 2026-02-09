struct FItemTipData
{
    UBackpackItemEntry M_ItemEntry;
    UWidget M_FromItem;
    EItemFromtype M_FromType = EItemFromtype::TYPE_OTHER;
    TArray<FItemTipsDetailsData> ItemTipDetailsArr;
}

UCLASS()
class UItemTip : UWndBase
{
    // UPROPERTY(BindWidget)
    // UCanvasPanel FrameItemInfo;

    // UPROPERTY(BindWidget)
    // URichTextBox TxtItemName;

    // UPROPERTY(BindWidget)
    // UCommonTextBlock TxtItemInfo;

    // UPROPERTY(BindWidget)
    // UCommonTextBlock TxtType;

    // UPROPERTY(BindWidget)
    // UImage ImgBgTitle;

    // UPROPERTY(BindWidget)
    // UImage ImgIconType;

    // UPROPERTY(BindWidget)
    // URichTextBox TxtWeight;

    // UPROPERTY(BindWidget)
    // URichTextBox TxtQuantity;

    UCanvasPanel FrameItemInfo;
    private URichTextBox TxtItemName;
    private UCommonTextBlock TxtItemInfo;
    private UCommonTextBlock TxtType;
    private UImage ImgBgTitle;
    private UImage ImgIconType;
    private URichTextBox TxtWeight;
    private URichTextBox TxtQuantity;
    private UDynamicEntryBox ListInfoDettails;
    private UCanvasPanel FrameWQ;

    private TArray<UItemTipsDetails> ItemDetials;

    UBackpackItemEntry ItemEntry;
    EItemFromtype FromType;
    UWidget FromItem;

    TArray<FGameplayMessageListenerHandle> HandleList;

    UItemTipPosition ItemTipPosition;

    bool bAddEvent = true;

    private const FName _TickTag_AddEventFuc = n"_TickTag_AddEventFuc";

    private void _ResetDetailsList(bool bShow)
    {
        if(!IsValid(ListInfoDettails))
        {
            return;
        }

        ListInfoDettails.Reset();
        ItemDetials.Empty();
        ListInfoDettails.SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    }

    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        FrameItemInfo = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameItemInfo"));
        TxtItemName = Cast<URichTextBox>(UMGWidget.FindChildWidget(n"TxtItemName"));
        TxtItemInfo = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtItemInfo"));
        TxtType = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtType"));
        ImgBgTitle = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgBgTitle"));
        ImgIconType = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgIconType"));
        TxtWeight = Cast<URichTextBox>(UMGWidget.FindChildWidget(n"TxtWeight"));
        TxtQuantity = Cast<URichTextBox>(UMGWidget.FindChildWidget(n"TxtQuantity"));
        ListInfoDettails = Cast<UDynamicEntryBox>(UMGWidget.FindChildWidget(n"ListInfoDettails"));
        FrameWQ = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameWQ"));

        SetDefaultShowVisibility(ESlateVisibility::HitTestInvisible); // 此界面不可交互
        SetCanAutoActivateWidgetOnWndShow(false);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        Log("UItemTip OnShow");
        auto ThisWndData = Cast<UItemTipWndData>(WndData);
        if(ThisWndData != nullptr)
        {
            SetData(ThisWndData.ItemTipData);
        }   

        auto TickMgr = GetOrCreateTickContainer();
        TickMgr.UnRegisterTick(_TickTag_AddEventFuc);
        TickMgr.RegisterTick(_TickTag_AddEventFuc, 0, FOnCommonTickFired(this, n"_AddEventFuc"));
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        Log("UItemTip OnHide");

        GetOrCreateTickContainer().UnRegisterTick(_TickTag_AddEventFuc);
        _ResetDetailsList(false);
        RemoveEventFuc();
    }

    UFUNCTION()
    private void _AddEventFuc(float32 DeltaSec)
    {
        if(bAddEvent)
        {
            AddEventFuc();
            bAddEvent = false;
        }
    }

    // UFUNCTION(BlueprintOverride)
    // void Construct()
    // {
        
    // }

    // UFUNCTION(BlueprintOverride)
    // void Destruct()
    // {
    //     RemoveEventFuc();
    // }

    void RemoveEventFuc()
    {
        UGameplayMessageSubsystem GPMSubSystem = UGameplayMessageSubsystem::Get();
        if(IsValid(GPMSubSystem))
        {
            for(auto KeyValue : HandleList)
            {
                UGameplayMessageSubsystem::Get().UnregisterListener(KeyValue);
            }
        }
        HandleList.Empty();
    }

    void AddEventFuc()
    {
        RemoveEventFuc();
        FGameplayMessageListenerHandle Handle1 = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_MouseEvent_MouseDown,this,n"OnEventMouseDown",FPointerEventParam());
        HandleList.Add(Handle1);
    }

    // 此接口疑似废弃
    UFUNCTION()
    void SetData(FItemTipData ItemTipData)
    {
        ItemEntry = ItemTipData.M_ItemEntry;
        FromType = ItemTipData.M_FromType;
        FromItem = ItemTipData.M_FromItem;

        ItemTipPosition = NewObject(this, UItemTipPosition);
        ItemTipPosition.SetData(this);

        //ULyraInventoryItemInstance LyraInventoryItemInstance = ItemEntry.GetEntryItemInstance();
        
        FItemData ItemData;
        ItemEntry.GetCacheItemData(ItemData);

        FString ColorStr = BagUtil::GetItemColorStr(ItemEntry.GetItemQuality());
        FString NameStr = f"<span color=\"{ColorStr}\">{ItemEntry.GetItemName()}</> ";
        //物品名
        TxtItemName.SetText(FText::FromString(NameStr));
        FLinearColor ItemQuality = BagUtil::GetItemQuality(ItemEntry.GetItemQuality(),1);
        //物品品质
        ImgBgTitle.SetColorAndOpacity(ItemQuality);
        //物品详情
        FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(ItemEntry.GetItemID());
        TxtItemInfo.SetText(ItemCfg.DetailedDesc);

        // int SellPrice = ItemEntry.GetEntryItemSellPrice();
        // FString PriceStr = BagUtil::GetNumStr(SellPrice);
        // TxtValue.SetText(FText::FromString(PriceStr));

        int StackCount = ItemEntry.GetEntryStackCount();
        // float FSellPrice = SellPrice;
        // int OnePrice = Math::FloorToInt(FSellPrice/StackCount);
        // FString OnePriceStr = BagUtil::GetNumStr(OnePrice);
        // TxtUnitPriceNum.SetText(FText::FromString(OnePriceStr));

        EItemType ItemType = ItemEntry.GetItemType();
        FText TypeStr = StringUtil::GetItemTypeName(ItemType);
        //物品类型
        TxtType.SetText(TypeStr);
        //物品类型Icon
        auto ItemTypeIconPath = BagUtil::GetItemTypeIcon(ItemEntry.GetItemType());
        WidgetFunc::SetImageBrushByUIResID(ImgIconType, ItemTypeIconPath);

        int32 Weight = ItemEntry.GetEntryItemWeight();
        FString WeightStr = BagUtil::GetNumStr(Weight);
        //物品重量
        TxtWeight.SetText(FText::FromString(WeightStr));

        // int32 Quantity = ItemEntry.GetMaxOwnedCount();
        FString QuantityStr = BagUtil::GetNumStr(StackCount);
        //物品堆叠数
        TxtQuantity.SetText(FText::FromString(QuantityStr));

        //物品单价
        TArray<FItemTipsDetailsData> ItemTipDetailsArr;
        FItemTipsDetailsData DetailsData01;
		DetailsData01.DetailsType = EItemTipsDetailsType::Currency;
        DetailsData01.DetailsNum = StringUtil::FormatInt(ItemCfg.BaseCoinValue);
		ItemTipDetailsArr.Add(DetailsData01);
        _ResetDetailsList(ItemTipDetailsArr.Num() > 0);
        for(auto& DetailData : ItemTipDetailsArr)
        {
            auto InfoDetails = Cast<UItemTipsDetails>(ListInfoDettails.CreateEntry());
            if(IsValid(InfoDetails))
            {
                InfoDetails.SetData(DetailData);
                ItemDetials.Add(InfoDetails);
            }
        }

        bAddEvent = true;
    }

    UFUNCTION()
    void SetDataByItemInfo(FItemHoverTipsFrameData TipData)
    {
        if(!IsValid(ListInfoDettails))
        {
            return;
        }

        int32 ItemCfgID = TipData.ItemCfgID;
        FTableCfg_Item ItemData = DTConfigUtil::GetItemCfgByID(ItemCfgID);
        
        FString ColorStr = BagUtil::GetItemColorStr(ItemData.Quality);
        FString NameStr = f"<span color=\"{ColorStr}\">{ItemData.Name}</> ";
        TxtItemName.SetText(FText::FromString(NameStr));

        FLinearColor ItemQuality = BagUtil::GetItemQuality(ItemData.Quality,1);
        ImgBgTitle.SetColorAndOpacity(ItemQuality);

        TxtItemInfo.SetText(ItemData.BriefDesc);

        FString TypeStr = StringUtil::GetItemTypeName(ItemData.ItemType).ToString();
        TxtType.SetText(FText::FromString(TypeStr));

        auto ItemTypeIconPath = BagUtil::GetItemTypeIcon(ItemData.ItemType);
        WidgetFunc::SetImageBrushByUIResID(ImgIconType, ItemTypeIconPath);

        FString WeightStr = BagUtil::GetNumStr(ItemData.Weight);
        TxtWeight.SetText(FText::FromString(WeightStr));

        FString QuantityStr = String::Conv_IntToString(TipData.ItemNum);;
        TxtQuantity.SetText(FText::FromString(QuantityStr));

        _ResetDetailsList(TipData.ItemTipDetailsArr.Num() > 0);

        if(TipData.bIgnornWQ)
        {
            FrameWQ.SetVisibility(ESlateVisibility::Collapsed);
        }
        else
        {
            FrameWQ.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        }

        for(auto& DetailData : TipData.ItemTipDetailsArr)
        {
            auto InfoDetails = Cast<UItemTipsDetails>(ListInfoDettails.CreateEntry());
            if(IsValid(InfoDetails))
            {
                InfoDetails.SetData(DetailData);
                ItemDetials.Add(InfoDetails);
            }
        }

        bAddEvent = true;
    }

    UFUNCTION()
    void OnEventMouseDown(FGameplayTag GameTag, FPointerEventParam MouseInfo)
    {
        bool bInWidget = BagUtil::TouchInWidget(this.FrameItemInfo,MouseInfo.PointerEvent);
        if(!bInWidget)
        {
            BagUtil::HideItemTips();
        }
    }

    // UFUNCTION(BlueprintOverride)
    // void Tick(FGeometry MyGeometry, float InDeltaTime)
    // {
    //     if(bAddEvent)
    //     {
    //         AddEventFuc();
    //         bAddEvent = false;
    //     }
    // }
}