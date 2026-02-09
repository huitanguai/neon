class UCombatCureItemHud_as : UUserWidget
{   
    
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation Blood_VX;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimItemHudStart;

    // UPROPERTY(BindWidget)
    // UCommonRichTextBlock TxtItemNum;

    UPROPERTY(BindWidget)
    URichTextBox TxtNum;

    UPROPERTY(BindWidget)
    UCommonTextBlock CommonTextBlock_Blood;

    UPROPERTY(BindWidget)
    UImage ImageItem;

    UPROPERTY()
    FString TxtNumColor = "#FFFFFF77";

    UPROPERTY()
    FSlateColor IconNormalColor;

    UPROPERTY()
    FSlateColor IconLowColor;

    TArray<FGameplayMessageListenerHandle> MessageHandleList;

    FTimerHandle CheakCureItemTimerHanld;

    UFUNCTION(BlueprintOverride)
    void PreConstruct(bool IsDesignTime)
    {
       
    }

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        MessageHandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::MessageTag_Backpack_ItemChanged,this,n"OnItemChanged",FBackpackItemChangeMessage()));
        MessageHandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::ItemTag_WheelCureItem_ChangeSlot,this,n"OnWheelCureItemChangeSlot",FLyraVerbMessage()));
        SetInitValue();
        //Print("xuyongqi  UCombatCureItemHud_as Construct begin");
        APlayerController Controller =  GetOwningPlayer();
        if (!IsValid(Controller)) 
        {
            TimeCheakCureItem();
            return;
        }

        APlayerState PlayerState = Controller.PlayerState;
        if (!IsValid(PlayerState)) 
        {
            TimeCheakCureItem();
            return;
        }

        UBackpackComponent BackpackC = PlayerState.GetComponentByClass(UBackpackComponent);
        if (!IsValid(BackpackC)) 
        {
           TimeCheakCureItem();
           return;
        }
        //Print("xuyongqi  UCombatCureItemHud_as Construct  end");
	    TimeCheakCureItem();

    }

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
        //Print("xuyongqi  UCombatCureItemHud_as OnInitialized begin");
    }

    void TimeCheakCureItem()
    {
        EndTimeCheakCureItem();
        CheakCureItemTimerHanld = System::SetTimer(this,"DelayUpdateCureItemHudCountVal", 3 ,true);
    }
    
    void EndTimeCheakCureItem()
    {
        System::ClearAndInvalidateTimerHandle(CheakCureItemTimerHanld);
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        SetInitValue();
        UGameplayMessageSubsystem MessageSubsystem = UGameplayMessageSubsystem::Get();
        if(IsValid(MessageSubsystem))
        {
            for(auto KeyValue : MessageHandleList)
            {
                MessageSubsystem.UnregisterListener(KeyValue);
            }
        }
        MessageHandleList.Empty();
    }


    UFUNCTION()
    void OnItemChanged(FGameplayTag GameTag, FBackpackItemChangeMessage Payload)
    {
        //Print("xuyongqi  UCombatCureItemHud_as OnItemChanged  begin");
        APlayerController Controller =  GetOwningPlayer();
        if (!IsValid(Controller)) return;

        APlayerState PlayerState = Controller.PlayerState;
		if (!IsValid(PlayerState)) return;
			
        UBackpackComponent BackpackC=  PlayerState.GetComponentByClass(UBackpackComponent);
	    if (!IsValid(BackpackC)) return;
		
        
        if(Payload.BackpackComponent.GetOwner() != Controller.PlayerState)
        {
            return;
        }

        ULyraInventoryItemInstance InventoryItemInstance = BackpackC.GetItemInstanceByItemUID(Payload.UID);
        if (!IsValid(InventoryItemInstance)) return;

        if(InventoryItemInstance.GetItemDetailType() != EItemDetailType::Basic_CureHp)
        {
            return;
        }

        ShowParentHUD();

        int32 ItemID = BackpackC.GetWheelSelectCureItemID();

        if(ItemID != Payload.ItemID)
        {
            return;
        }


        
        if(Payload.Delta > 0 && Payload.CurChangeReason == EInventoryChangeReason::PickUp)
        {
            FString ItemStr = f"+ {Payload.Delta}";
            FText ItemNum = FText::FromString(ItemStr);
            CommonTextBlock_Blood.SetText(ItemNum);
            FWidgetAnimationDynamicEvent InDelegate;
            InDelegate.BindUFunction(this,n"OnPlayAnimOut");
            BindToAnimationFinished(Blood_VX, InDelegate);
            PlayAnimation(Blood_VX,0,1, EUMGSequencePlayMode::Forward, 1);
        }
        else
        {
            UpadteTextAndColor();
        }
    }

    UFUNCTION()
    void OnWheelCureItemChangeSlot(FGameplayTag GameTag, FLyraVerbMessage Payload)
    {
        //Print("xuyongqi OnWheelCureItemChangeSlot ");
        APlayerController Controller =  GetOwningPlayer();
        if (!IsValid(Controller)) 
        {
            return;
        }

        APlayerState PlayerState = Controller.PlayerState;
        if (!IsValid(PlayerState)) 
        {
            return;
        }

        if(Payload.Instigator != Controller.PlayerState)
        {
            return;
        }

        UpadteTextAndColor();
    }

    void ShowParentHUD()
    {
        UWidget FindParentWidget = CommonUI::FindParentWidgetOfType(this, UNeonCombatHUDLayout_as);
        UNeonCombatHUDLayout_as FindParentCombatHUD = Cast<UNeonCombatHUDLayout_as>(FindParentWidget);
        if(nullptr == FindParentCombatHUD) return;
        FindParentCombatHUD.SetIsShowCombat(true);
    }

    UFUNCTION()
    void OnPlayAnimOut()
    {
        UnbindAllFromAnimationFinished(Blood_VX);
        UpadteTextAndColor();
    }

    UFUNCTION()
    void DelayUpdateCureItemHudCountVal()
    {
        if(UpadteTextAndColor())
        {
            EndTimeCheakCureItem();
        }
    }

    bool UpadteTextAndColor()
    {
        APlayerController Controller =  GetOwningPlayer();
        if (!IsValid(Controller)) return false;

        APlayerState PlayerState = Controller.PlayerState;
		if (!IsValid(PlayerState)) return false;

        UBackpackComponent BackpackC=  PlayerState.GetComponentByClass(UBackpackComponent);
	    if (!IsValid(BackpackC)) return false;


        int32 CurItemID = BackpackC.GetWheelSelectCureItemID();

        int32 CurNum =  BackpackC.GetTotalQuantityByItemID(CurItemID, EItemSourceType::None);
        SetTextAndColor(CurItemID,  CurNum);
        return true;
    }


    void SetTextAndColor(int32 ItemID, int32 ItemQuantity)
    {
        ShowParentHUD();
        SetVisibility(ESlateVisibility::SelfHitTestInvisible);

        FString ItemStr =  FText::AsNumber(ItemQuantity,FNumberFormattingOptions()).ToString();
        if(ItemQuantity < 10)
        {
            ItemStr = f"<span color=\"{TxtNumColor}\">0</>{ItemQuantity}";  
        }
        FText ItemNum = FText::FromString(ItemStr);

        TxtNum.SetText(ItemNum);

        // FItemData ItemData = FItemData();
        // bool HasGet = Neon::GetFItemDataByItemID( ItemID, ItemData);
        // if(HasGet)
        // {
        //     UTexture2D Texture =  Widget::GetBrushResourceAsTexture2D(ItemData.SceneBrush);
        //     ImageItem.SetBrushFromTexture(Texture);
        // }
        FTableCfg_Item ItemConfig = FTableCfg_Item();
        bool HasGet = Neon::GetFItemConfigByItemID( ItemID, ItemConfig);
        if(HasGet)
        {
            WidgetFunc::SetImageBrushByUIResID(ImageItem, ItemConfig.SilhouetteIcon, true);
        }
        if(ItemQuantity < 1)
        {
            ImageItem.SetBrushTintColor(IconLowColor);
        }
        else
        {
            ImageItem.SetBrushTintColor(IconNormalColor);
        }
    }

    void SetInitValue()
    {
        FString ItemStr = f"<span color=\"{TxtNumColor}\">0</>{0}";
        FText ItemNum = FText::FromString(ItemStr);
        TxtNum.SetText(ItemNum);
        ImageItem.SetBrushTintColor(IconLowColor);
    }
};