class UCombatGrenadeHud_as : UUserWidget
{   
    
    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation Grenade_vx;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimGrenadeStart;

    // UPROPERTY(BindWidget)
    // UCommonRichTextBlock TxtItemNum;

    UPROPERTY(BindWidget)
    URichTextBox TxtNum;

    UPROPERTY(BindWidget)
    UImage ImageItem;

    UPROPERTY(BindWidget)
    UCommonTextBlock CommonTextBlock_Grenade;

    UPROPERTY()
    FString TxtNumColor = "#ffffffff";


    UPROPERTY()
    FSlateColor IconNormalColor;

    UPROPERTY()
    FSlateColor IconLowColor;

    TArray<FGameplayMessageListenerHandle> MessageHandleList;

    FTimerHandle CheakGrenadeTimerHanld;

    UFUNCTION(BlueprintOverride)
    void PreConstruct(bool IsDesignTime)
    {
       
    }

    UFUNCTION(BlueprintOverride)
    void Construct()
    {   
        MessageHandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::MessageTag_Backpack_ItemChanged,this,n"OnItemChanged",FBackpackItemChangeMessage()));
        MessageHandleList.Add(UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::ItemTag_ProjectileBar_ChangeSlot,this,n"OnProjectileBarChangeSlot",FGrenadeToBagMessage()));
        SetInitValue();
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

        

        TimeCheakCureItem();
    }

    UFUNCTION(BlueprintOverride)
    void OnInitialized()
    {
    }

    void TimeCheakCureItem()
    {
        EndTimeCheakCureItem();
        CheakGrenadeTimerHanld = System::SetTimer(this,"DelayUpdateGrendeCountVal", 3 ,true);
    }
    
    void EndTimeCheakCureItem()
    {
        System::ClearAndInvalidateTimerHandle(CheakGrenadeTimerHanld);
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
        APlayerController Controller =  GetOwningPlayer();
        if (!IsValid(Controller)) return;

        APlayerState PlayerState = Controller.PlayerState;
		if (!IsValid(PlayerState)) return;
			
        UBackpackComponent BackpackC=  PlayerState.GetComponentByClass(UBackpackComponent);
	    if (!IsValid(BackpackC)) return;
		
        ULyraInventoryItemInstance InventoryItemInstance = BackpackC.GetItemInstanceByItemUID(Payload.UID);
        if (!IsValid(InventoryItemInstance)) return;
        
        if(Payload.BackpackComponent.GetOwner() != Controller.PlayerState)
        {
            return;
        }

        int32 GrenadeID = InventoryItemInstance.GetStatTagStackCount(GameplayTags::ItemTag_GrenadeID);
        if(GrenadeID <= 0)
        {
            return;
        }

        ShowParentHUD();
        
        int32 ItemID = InventoryItemInstance.GetItemID();


        int32 CurGrenadeItemID = BackpackC.GetWheelSelectGrenadeItemID();


        if(CurGrenadeItemID == ItemID && Payload.Delta > 0 && Payload.CurChangeReason == EInventoryChangeReason::PickUp)
        {
            FString ItemStr = f"+ {Payload.Delta}";
            FText ItemNum = FText::FromString(ItemStr);
            CommonTextBlock_Grenade.SetText(ItemNum);
            FWidgetAnimationDynamicEvent InDelegate;
            InDelegate.BindUFunction(this,n"OnPlayAnimOut");
            BindToAnimationFinished(Grenade_vx, InDelegate);
            PlayAnimation(Grenade_vx,0,1, EUMGSequencePlayMode::Forward, 1);
        }
        else
        {
            UpadteTextAndColor();
        }
    }

    UFUNCTION()
    void OnProjectileBarChangeSlot(FGameplayTag GameTag, FGrenadeToBagMessage Payload)
    {
        APlayerController Controller =  GetOwningPlayer();
        if (!IsValid(Controller)) 
        {
            return;
        }

        APlayerState PlayerState = Controller.PlayerState;
        if (!IsValid(Controller.PlayerState)) 
        {
            return;
        }

        if(Payload.Instigator != PlayerState)
        {
            return;
        }

        if(Payload.ItemID < 0)
        {
            UpadteTextAndColor();
        }
        else
        {

            
            UBackpackComponent BackpackC = PlayerState.GetComponentByClass(UBackpackComponent);
            if (!IsValid(BackpackC)) return;
            int32 CurNum =  BackpackC.GetTotalQuantityByItemID(Payload.ItemID, EItemSourceType::None);
            SetTextAndColor(Payload.ItemID, CurNum);     
        }
             
    }

    void ShowParentHUD()
    {
        UWidget FindParentWidget = CommonUI::FindParentWidgetOfType(this, UNeonCombatHUDLayout_as);
        UNeonCombatHUDLayout_as FindParentCombatHUD = Cast<UNeonCombatHUDLayout_as>(FindParentWidget);
        if(nullptr == FindParentCombatHUD) return;
        FindParentCombatHUD.SetIsShowEquipmen(true);
    }

    UFUNCTION()
    void OnPlayAnimOut()
    {
        UnbindAllFromAnimationFinished(Grenade_vx);
        UpadteTextAndColor();
    }

    UFUNCTION()
    void DelayUpdateGrendeCountVal()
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

        int32 CurGrenadeItemID = BackpackC.GetWheelSelectGrenadeItemID();

        int32 CurNum =  BackpackC.GetTotalQuantityByItemID(CurGrenadeItemID, EItemSourceType::None);

       SetTextAndColor(CurGrenadeItemID, CurNum);
       return true;
    }

    void SetTextAndColor(int32 ItemID, int32 ItemQuantity)
    {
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