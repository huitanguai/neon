struct FCommonPopupItemListPopupCfg
{
    FText Title = NeonL10N::GetCodeText("1113");
    FText Title01 = NeonL10N::GetCodeText("1110");
    FText Title02 = NeonL10N::GetCodeText("1111");
    FText Title03 = NeonL10N::GetCodeText("1112");
    FText Title03_1 = NeonL10N::GetCodeText("1112");
    FText TxtCancel = NeonL10N::GetCodeText("Cancel");
    FText TxtConfirm = NeonL10N::GetCodeText("Confirm");
}

class UCommonItemListPopup : UWndBase
{
    private UUMGCommonItemListPopup PopupWidget;

    FOnButtonClickedEvent OnEnter;
    FOnButtonClickedEvent OnCancel;

    TArray<FCommonPopupItemData> M_ItemListData;

    UFUNCTION(BlueprintOverride)
    private void OnCreated()
    {
        PopupWidget = Cast<UUMGCommonItemListPopup>(UMGWidget);
        UMGWidget.bIsFocusable = false;
        RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);

    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
        PopupWidget.BtnEnter.OnClicked.AddUFunction(this, n"BtnEnterOnClick");
        PopupWidget.BtnEnter.OnHovered.AddUFunction(this, n"BtnEnterOnHovered");
        PopupWidget.BtnEnter.OnUnhovered.AddUFunction(this, n"BtnEnterOnUnHovered");
        PopupWidget.BtnCancel.OnClicked.AddUFunction(this, n"BtnCancelOnClick");
        PopupWidget.BtnCancel.OnHovered.AddUFunction(this, n"BtnCancelOnHovered");
        PopupWidget.BtnCancel.OnUnhovered.AddUFunction(this, n"BtnCancelOnUnHovered");
        PopupWidget.LoopItem.OnRefreshItemByStep.AddUFunction(this, FName("UpdateListItem"));
        M_ItemListData.Empty();

        auto ThisWndData = Cast<UCommonPopupItemListData>(WndData);
        if(ThisWndData.IsValid_())
        {
            FShowCommonPopupItemListData ShowData = ThisWndData.GetShowData();
            SetData(ShowData.TitleData, ShowData.ItemList);
            if (ShowData.OnEnter.Obj.IsValid_())
            {
                OnEnter.AddUFunction(ShowData.OnEnter.Obj, ShowData.OnEnter.FuncName);
            }
            if (ShowData.OnCancel.Obj.IsValid_())
            {
                OnCancel.AddUFunction(ShowData.OnCancel.Obj, ShowData.OnCancel.FuncName);
            }
        }

        PopupWidget.BtnEnter.SetFocus();
    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        M_ItemListData.Empty();
        OnEnter.Clear();

        if(OnCancel.IsBound())
        {
            auto TempDelegate = OnCancel;
            OnCancel = FOnButtonClickedEvent();
            TempDelegate.Broadcast();
        }
    }

    UFUNCTION(BlueprintOverride)
    private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
    {
        if(InputTag == GameplayTags::UI_Action_Escape)
        {
            Log(f"UCommonItemListPopup Esc to close wnd");
            Hide();
        }
    }

    void SetData(FCommonPopupItemListPopupCfg TitleData, TArray<FCommonPopupItemData> ItemData)
    {
        PopupWidget.TxtTitle.SetText(TitleData.Title);
        PopupWidget.TxtListTitle01.SetText(TitleData.Title01);
        PopupWidget.TxtListTitle02.SetText(TitleData.Title02);
        PopupWidget.TxtListTitle03.SetText(TitleData.Title03);
        if(PopupWidget.TxtCancel !=nullptr) PopupWidget.TxtCancel.SetText(TitleData.TxtCancel);
        if(PopupWidget.TxtConfirm !=nullptr) PopupWidget.TxtConfirm.SetText(TitleData.TxtConfirm);
        
        M_ItemListData = ItemData;
        int32 Count = ItemData.Num();
        PopupWidget.LoopItem.SetItemCount(Count);
        if(TitleData.Title03_1.IsEmpty() || TitleData.Title03_1.EqualTo(NeonL10N::GetCodeText("1112")))
        {
            SetTotalValue();
        }
        else
        {
            PopupWidget.TxtListTitle03_1.SetText(TitleData.Title03_1);
        }
    }

    void SetTotalValue()
    {
        auto ClientSys = UNeonClientSysMgr::Get();
        int32 TotalCost = ClientSys.NeonShoppingCartSys.GetTotalCartValue();
        PopupWidget.TxtListTitle03_1.SetText(Text::Conv_IntToText(TotalCost));
    }

    UFUNCTION()
    void BtnEnterOnClick()
    {
        auto TempDelegate = OnEnter;
        OnEnter = FOnButtonClickedEvent();
        OnCancel.Clear();
        Hide();
        TempDelegate.Broadcast();
    }

    UFUNCTION()
    void BtnEnterOnHovered()
    {
        PopupWidget.TxtConfirm.SetColorAndOpacity(PopupWidget.OnHoveredColor);
    }

    UFUNCTION()
    void BtnEnterOnUnHovered()
    {
        PopupWidget.TxtConfirm.SetColorAndOpacity(PopupWidget.OnUnHoveredColor);
    }

    UFUNCTION()
    void BtnCancelOnClick()
    {
        auto TempDelegate = OnCancel;
        OnCancel = FOnButtonClickedEvent();
        OnEnter.Clear();
        Hide();
        TempDelegate.Broadcast();
    }

    UFUNCTION()
    void BtnCancelOnHovered()
    {
        PopupWidget.TxtCancel.SetColorAndOpacity(PopupWidget.OnHoveredColor);
    }

    UFUNCTION()
    void BtnCancelOnUnHovered()
    {
        PopupWidget.TxtCancel.SetColorAndOpacity(PopupWidget.OnUnHoveredColor);
    }

    UFUNCTION()
    void UpdateListItem(UWidget InItem, int InIndex)
    {
        UCommonPopupItem ItemWidget = Cast<UCommonPopupItem>(InItem);
        if(ItemWidget !=nullptr && M_ItemListData.IsValidIndex(InIndex))
        {
            ItemWidget.SetData(M_ItemListData[InIndex]);
        }
    }
}