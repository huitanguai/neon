
class UItemWheelPanelWnd : UWndBase
{
    const FName _TickTag = n"ItemWheelPanelWnd_Tick";

    UItemWheelPanel ItemWheelWidget;

    //轮盘控制距离
    float MouseMinTriggerValue = 10;
    bool bStartTrigger = false;

    int32 SelectIndex = 0;
    float ToAngle = 0;

    FKey ItemWheelInKey;
    TArray<FItemWheelItemData> ItemList;
    FVector2D FirstPosition = FVector2D::ZeroVector;
    TArray<uint32> ActionEventBindingList;
    UNeonReticleWidgetBase ReticleWidget;
    float ReticleApla = 1;
    
    
    UFUNCTION(BlueprintOverride)
    void OnCreated()
    {
        ItemWheelWidget = Cast<UItemWheelPanel>(UMGWidget);
    }

    UFUNCTION(BlueprintOverride)
    void OnShow()
    {
       RegisterEvent();

       auto ThisWndData = Cast<UItemWheelWndData>(WndData);
       if(ThisWndData != nullptr)
       {
            SetData(ThisWndData.ItemWheelInKey, ThisWndData.ItemList);
       }
    }

    void SetData(FKey InKey ,TArray<UBackpackItemEntry> M_ItemList)
    {
        ItemWheelInKey = InKey;
        TMap<int32,FItemWheelItemData> TempMap;
        TempMap.Empty();
        ItemList.Empty();

        for(auto KeyValue : M_ItemList)
        {
            int32 ItemId = KeyValue.GetItemID();
            if(TempMap.Contains(ItemId))
            {
                FItemWheelItemData& Item = TempMap[ItemId];
                Item.Num = Item.Num + KeyValue.GetEntryStackCount();
            }else
            {
                FItemWheelItemData Item;
                Item.ItemEntry = KeyValue;
                Item.Num = KeyValue.GetEntryStackCount();
                TempMap.Add(ItemId,Item);
            }
        }
        SelectIndex = 0;
        ToAngle = 0;
        int32 SelectItemID = GettCurSelectItemID();
        int32 TempIndex = 0;
        for(auto KeyValue : TempMap)
        {
            FItemWheelItemData Item = KeyValue.GetValue();
            int32 ItemId = Item.ItemEntry.GetItemID();
            ItemList.Add(Item);
            if(SelectItemID == KeyValue.GetKey())
            {
                SelectIndex = TempIndex;
                ToAngle = SelectIndex * 60;
            }
            ++TempIndex;
        }

        
        ItemWheelWidget.PlayAnimation(ItemWheelWidget.AnimOnStart, 0, 1, EUMGSequencePlayMode::Forward, ItemWheelWidget.AnimOnStartSpeed);
        ItemWheelWidget.UnbindAllFromAnimationFinished(ItemWheelWidget.AnimOnOut);
        InitPanel();
    }

    void InitPanel()
    {
        FirstPosition = FVector2D::ZeroVector;
        bStartTrigger = false;
        //SelectIndex = 0;
        //ToAngle = 0;
        ACharacter PlayerCharacter = Gameplay::GetPlayerCharacter(0);
        if(PlayerCharacter != nullptr)
        {
            ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(PlayerCharacter);
            if(LyraCharacter != nullptr)
            {

                UEnhancedInputLocalPlayerSubsystem Subsystem = UEnhancedInputLocalPlayerSubsystem::Get(Gameplay::GetPlayerController(0));
                if(Subsystem != nullptr)
                {
                    FModifyContextOptions Options;
                    Subsystem.AddMappingContext(ItemWheelWidget.WheelHudIMappingContext, ItemWheelWidget.InputMapPriority,Options);
                }
                ULyraInputComponent LyraInputComponent = ULyraInputComponent::Get(LyraCharacter);
                if(LyraInputComponent != nullptr)
                {
                    FEnhancedInputActionEventBinding& ActionEventBinding = LyraInputComponent.BindAction(ItemWheelWidget.MouseAction, ETriggerEvent::Triggered, FEnhancedInputActionHandlerDynamicSignature(this, n"Input_Action"));
                    ActionEventBindingList.Add(ActionEventBinding.GetHandle());
                }
            }
            
        }

        for( int i = 0 ; i < 6 ; i++)
        {
             FItemWheelItemData ItemWheelItemData = GetItemEntry(i);
            UBackpackItemEntry ItemEntry = ItemWheelItemData.ItemEntry;
            bool bHasItem = false;
            if(ItemEntry != nullptr)
            {
                bHasItem = true;
            }
            switch(i)
            {
                case 0:
                    ItemWheelWidget.WBPRingItem1.SetData(ItemWheelItemData,i,SelectIndex);
                    if(bHasItem)
                    {
                        ItemWheelWidget.ImgRingLine1.SetBrushFromSoftTexture(ItemWheelWidget.HaveLine);
                    }else
                    {
                        ItemWheelWidget.ImgRingLine1.SetBrushFromSoftTexture(ItemWheelWidget.NoLine);
                    }
                    
                break;
                case 1:
                    ItemWheelWidget.WBPRingItem2.SetData(ItemWheelItemData,i,SelectIndex);
                    if(bHasItem)
                    {
                        ItemWheelWidget.ImgRingLine2.SetBrushFromSoftTexture(ItemWheelWidget.HaveLine);
                    }else
                    {
                        ItemWheelWidget.ImgRingLine2.SetBrushFromSoftTexture(ItemWheelWidget.NoLine);
                    }
                break;
                case 2:
                    ItemWheelWidget.WBPRingItem3.SetData(ItemWheelItemData,i,SelectIndex);
                    if(bHasItem)
                    {
                        ItemWheelWidget.ImgRingLine3.SetBrushFromSoftTexture(ItemWheelWidget.HaveLine);
                    }else
                    {
                        ItemWheelWidget.ImgRingLine3.SetBrushFromSoftTexture(ItemWheelWidget.NoLine);
                    }
                break;
                case 3:
                    ItemWheelWidget.WBPRingItem4.SetData(ItemWheelItemData,i,SelectIndex);
                    if(bHasItem)
                    {
                        ItemWheelWidget.ImgRingLine4.SetBrushFromSoftTexture(ItemWheelWidget.HaveLine);
                    }else
                    {
                        ItemWheelWidget.ImgRingLine4.SetBrushFromSoftTexture(ItemWheelWidget.NoLine);
                    }
                break;
                case 4:
                    ItemWheelWidget.WBPRingItem5.SetData(ItemWheelItemData,i,SelectIndex);
                    if(bHasItem)
                    {
                        ItemWheelWidget.ImgRingLine5.SetBrushFromSoftTexture(ItemWheelWidget.HaveLine);
                    }else
                    {
                        ItemWheelWidget.ImgRingLine5.SetBrushFromSoftTexture(ItemWheelWidget.NoLine);
                    }
                break;
                case 5:
                    ItemWheelWidget.WBPRingItem6.SetData(ItemWheelItemData,i,SelectIndex);
                    if(bHasItem)
                    {
                        ItemWheelWidget.ImgRingLine6.SetBrushFromSoftTexture(ItemWheelWidget.HaveLine);
                    }else
                    {
                        ItemWheelWidget.ImgRingLine6.SetBrushFromSoftTexture(ItemWheelWidget.NoLine);
                    }
                break;
            }
        }
        ShowItemDetail();
        ReticleWidget = GetReticleWidget();
        ReticleApla = 0;
         
    }

    void SetItemSelect(int32 Index)
    {
        if(Index != SelectIndex )
        {
            SelectIndex = Index;
            for( int i = 0 ; i < 6 ; i++)
            {
                switch(i)
                {
                    case 0:
                        ItemWheelWidget.WBPRingItem1.SetSelectIndex(SelectIndex);
                    break;
                    case 1:
                        ItemWheelWidget.WBPRingItem2.SetSelectIndex(SelectIndex);
                    break;
                    case 2:
                        ItemWheelWidget.WBPRingItem3.SetSelectIndex(SelectIndex);
                    break;
                    case 3:
                        ItemWheelWidget.WBPRingItem4.SetSelectIndex(SelectIndex);
                    break;
                    case 4:
                        ItemWheelWidget.WBPRingItem5.SetSelectIndex(SelectIndex);
                    break;
                    case 5:
                        ItemWheelWidget.WBPRingItem6.SetSelectIndex(SelectIndex);
                    break;
                }
            }
            ShowItemDetail();
        }
    }

    FItemWheelItemData GetItemEntry(int Index)
    {
        FItemWheelItemData BackData;
        if(Index < ItemList.Num())
        {
            BackData = ItemList[Index];
        }
        
        return BackData;
    }

    void SetSelectItemToUpdate()
    {
         FItemWheelItemData ItemWheelItemData = GetItemEntry(SelectIndex);
        UBackpackItemEntry ItemEntry = ItemWheelItemData.ItemEntry;
        // to do 设置选中数据
        if(ItemWheelInKey == EKeys::R)
        {
            if(ItemEntry != nullptr)
            {
                UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
                if(BackpackComponent != nullptr)
                {
                    BackpackComponent.SetWeaponBullet_Server(ItemEntry.GetItemID());
                }
                
            }
        }
        else if(ItemWheelInKey == EKeys::Three)
        {
            if(ItemEntry != nullptr)
            {
                UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(ItemWheelWidget.GetOwningPlayer().PlayerState);
                BackpackComponent.ActivateEquipGrenade(ItemEntry.GetEntryItemSlotIndex(),ItemEntry.GetUID());
            }
            
        }
        else if(ItemWheelInKey == EKeys::Four)
        {
            if(ItemEntry != nullptr)
            {  
                UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(ItemWheelWidget.GetOwningPlayer().PlayerState);
                BackpackComponent.EquipWheelCureItem(ItemEntry.GetEntryItemSlotIndex(),ItemEntry.GetUID());
            }
        }
    }

    int32 GettCurSelectItemID()
    {
        if(ItemWheelInKey == EKeys::R)
        {
            APlayerController PC = Gameplay::GetPlayerController(0);
            if (!IsValid(PC)) return 0;
            APawn Pawn = PC.GetControlledPawn();
            if(Pawn == nullptr) return 0;
            ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(Pawn);
            if(LyraCharacter == nullptr) return 0;
            UNeonWeaponStateComponent  WeaponStateComponent = UNeonWeaponStateComponent::FindWeaponStateComponent(LyraCharacter);
            if(WeaponStateComponent == nullptr) return 0;
            ULyraWeaponInstance WeaponInstance = WeaponStateComponent.GetActiveEquipItemInstance();
            if(WeaponInstance == nullptr) return 0;
            
            UNeonShootWeaponInstance ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(WeaponInstance);
            return ShootWeaponInstance.GetCurrentMagazineItemID();
        }
        else if(ItemWheelInKey == EKeys::Three)
        {
            APlayerController PC = Gameplay::GetPlayerController(0);
            if (!IsValid(PC)) return 0;
            UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
            if(BackpackComponent == nullptr) return 0;
            return BackpackComponent.GetWheelSelectGrenadeItemID();
        }
        else if(ItemWheelInKey == EKeys::Four)
        {   
            UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
            if(BackpackComponent == nullptr) return 0;
            return BackpackComponent.GetWheelSelectCureItemID(); 
        }
        return 0;
    }

    
    void ShowItemDetail()
    {
        FItemWheelItemData ItemWheelItemData = GetItemEntry(SelectIndex);
        UBackpackItemEntry ItemEntry = ItemWheelItemData.ItemEntry;
        if(ItemEntry != nullptr)
        {
            ViewUtil::SetActive(ItemWheelWidget.Info,true);

            ULyraInventoryItemInstance LyraInventoryItemInstance = ItemEntry.GetEntryItemInstance();
            int32 StackCount = ItemWheelItemData.Num;//ItemEntry.GetEntryStackCount();
            ItemWheelWidget.TxtNum.SetText(FText::AsNumber(StackCount,FNumberFormattingOptions()));
            
            // FItemData ItemData;
            // LyraInventoryItemInstance.GetCacheItemData(ItemData);
            // ImgSelectIcon.SetBrushResourceObject(ItemData.BackpackBrush.ResourceObject);
            WidgetFunc::SetImageBrushByUIResID(ItemWheelWidget.ImgSelectIcon, ItemEntry.GetItemSmallIcon());
            // FString ColorStr = BagUtil::GetItemColorStr(LyraInventoryItemInstance.GetItemQuality());
            // FString NameStr = f"<span color=\"{ColorStr}\">{ItemData.Name}</> ";
            ItemWheelWidget.SelectItemName.SetText(ItemEntry.GetItemName());

            ItemWheelWidget.SelectItemInfo.SetText(ItemEntry.GetItemDetailedDesc());



        }else
        {
            ViewUtil::SetActive(ItemWheelWidget.Info,false);
        }

    }

    UFUNCTION(BlueprintOverride)
    void OnHide()
    {
        UnRegisterEvent();
        ACharacter PlayerCharacter = Gameplay::GetPlayerCharacter(0);
        if(PlayerCharacter != nullptr)
        {
            ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(PlayerCharacter);
            if(LyraCharacter != nullptr)
            {

                ULyraInputComponent LyraInputComponent = ULyraInputComponent::Get(LyraCharacter);
                if(LyraInputComponent != nullptr)
                {
                    for(auto KeyValue : ActionEventBindingList)
                    {
                        LyraInputComponent.RemoveBindingByHandle(KeyValue);
                    }
                }
            }
            
            
        }

        UEnhancedInputLocalPlayerSubsystem Subsystem = UEnhancedInputLocalPlayerSubsystem::Get(Gameplay::GetPlayerController(0));
        if(Subsystem != nullptr)
        {
            FModifyContextOptions Options;
            Subsystem.RemoveMappingContext(ItemWheelWidget.WheelHudIMappingContext,Options);
        }
        bStartTrigger = false;

         if(ReticleWidget != nullptr)
        {
            ReticleWidget.SetRenderOpacity(1);
            FLinearColor CrossHairsColor = ReticleWidget.CrossHairsColor;
            CrossHairsColor.A = 1;
            if(ReticleWidget.CrossHairs != nullptr)
            {
                ReticleWidget.CrossHairs.ChangeColor(CrossHairsColor);
            }
            if(PlayerCharacter != nullptr)
            {
                ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(PlayerCharacter);
                UNeonWeaponStateComponent NeonWeaponStateComponent = LyraCharacter.GetWeaponStateComponent();
                if(NeonWeaponStateComponent != nullptr)
                 {
                   NeonWeaponStateComponent.SetCurrentCrosshairVisible(true,EHiddenCrossHairSource::ItemWheel);
                 }
            }

        }

         MarkUtil::HideCommonMarkDot();
    }

    UFUNCTION()
    void CloseUI()
    {
        if(ItemWheelWidget.IsAnimationPlaying(ItemWheelWidget.AnimOnOut))
        {
            return;
        }
        FWidgetAnimationDynamicEvent InDelegate;
        InDelegate.BindUFunction(this,n"OnAnimOnOutFinished");
        ItemWheelWidget.BindToAnimationFinished(ItemWheelWidget.AnimOnOut,InDelegate);
        ItemWheelWidget.PlayAnimation(ItemWheelWidget.AnimOnOut, 0, 1, EUMGSequencePlayMode::Forward, ItemWheelWidget.AnimOnOutSpeed);
        SetSelectItemToUpdate();
        ReticleApla = 1;
    }




    UFUNCTION()
    void OnAnimOnOutFinished()
    {
        ItemWheelWidget.UnbindAllFromAnimationFinished(ItemWheelWidget.AnimOnOut);
        ItemWheelWidget.PlayAnimation(ItemWheelWidget.AnimOnOut, 1.0, 1, EUMGSequencePlayMode::Reverse, 5.0, false);
        Hide();
    }

    UFUNCTION()
    void Input_Action(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, UInputAction SourceAction)
    {
        //显示鼠标位置
        MarkUtil::ShowCommonMarkDot();
        FVector2D CurPosition = BagUtil::GetMousePosition();//ActionValue.GetAxis2D();
        UMarkMgr MarkMgr = UMarkMgr::Get();
        FVector2D ScreenPos = MarkMgr.GetScreenCenterPosition();
        if(FirstPosition == FVector2D::ZeroVector)
        {
            APlayerController PC = Gameplay::GetPlayerController(0);
            if(IsValid(PC))
            {
                // float ScreenScale = WidgetLayout::GetViewportScale();
                // FVector2D WidgetPos = BagUtil::GetWidgetPosition(ItemWheelWidget.CanvasPanel);
                // FVector2D LocalSize = Slate::GetLocalSize(ItemWheelWidget.CanvasPanel.GetCachedGeometry());
                // WidgetPos = FVector2D(WidgetPos.X + LocalSize.X/2 ,WidgetPos.Y+ LocalSize.Y/2)*ScreenScale;
                PC.SetMouseLocation(int(ScreenPos.X),int(ScreenPos.Y));
                CurPosition = ScreenPos;
            }
            FirstPosition = ScreenPos;

        }
        bStartTrigger = false;
        if(!bStartTrigger)
        {
            float Len = CurPosition.Distance(ScreenPos);
            if(Len >= MouseMinTriggerValue )
            {
                bStartTrigger = true;
            }
        }

        if(bStartTrigger)
        {
            FVector2D Newdif = CurPosition - ScreenPos;
            Newdif.Y = - Newdif.Y;
            Newdif.Normalize();
            FVector2D StartDir = FVector2D(0,1);
            float Dot = StartDir.DotProduct(Newdif);
            Dot = Math::Clamp(Dot,-1.0f,1.0f);
            float Ahd = Math::Acos(Dot);
            float CP = Newdif.CrossProduct(StartDir);
            if (CP < 0)
            {
                Ahd = - Ahd + 2 * PI;
            }
            ToAngle = Math::RadiansToDegrees(Ahd);
            int32 Index = Math::FloorToInt(ToAngle/60.0f);
            ToAngle = NormalizeAngle(ToAngle);
            ToAngle =  Index * 60; 
            SetItemSelect(Index);
        }
        

    }

    float NormalizeAngle(float Angle)
    {
        float BackData = Angle;
        if(Angle > 180)
        {
            BackData = Angle - 360;
        }
        return BackData;
    }

    void RegisterEvent()
    {
        GetOrCreateTickContainer().RegisterTick(_TickTag, 0, FOnCommonTickFired(this, n"WndTick"));
    }

    void UnRegisterEvent()
    {
        GetTickContainer().UnRegisterTick(_TickTag);
    }

    UFUNCTION()
     void WndTick(float32 RealDeltaSecSinceLastCall)
    {
        UWndBase CommonActivatableWidget = ViewUtil::GetWnd(GameMainWndName::BagPanel);
        if(CommonActivatableWidget != nullptr)
        {
            Input_Action(FInputActionValue(),0,0,nullptr);
        }

        float CurAngle = ItemWheelWidget.FrameRingSelect.GetRenderTransformAngle();
        if(ToAngle > CurAngle)
        {
            if(ToAngle - CurAngle > 180)
            {
                CurAngle = CurAngle + 360;
            }
        }else
        {
            if(CurAngle - ToAngle > 180)
            {
                CurAngle = CurAngle - 360;
            }
        }
        //float NewAngle = Math::Lerp(CurAngle,ToAngle,0.5);
        float Dir =  ToAngle - CurAngle > 0 ? 1.0 : -1.0;

        float NewAngle = CurAngle + Dir * ItemWheelWidget.PerFramLerpAngle;

        NewAngle = (NewAngle * Dir > ToAngle * Dir) ? ToAngle : NewAngle;
        

        ItemWheelWidget.FrameRingSelect.SetRenderTransformAngle(NewAngle);

        if(ReticleWidget != nullptr)
        {
            float CurAlpa = ReticleWidget.GetRenderOpacity();
            float NewAlpa = Math::Lerp(CurAlpa,ReticleApla,0.1);
            ReticleWidget.SetRenderOpacity(NewAlpa);
            FLinearColor CrossHairsColor = ReticleWidget.CrossHairsColor;
            CrossHairsColor.A = NewAlpa;
            if(ReticleWidget.CrossHairs != nullptr)
            {
                ReticleWidget.CrossHairs.ChangeColor(CrossHairsColor);
            }

            ACharacter PlayerCharacter = Gameplay::GetPlayerCharacter(0);
            if(PlayerCharacter != nullptr)
            {
                ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(PlayerCharacter);
                UNeonWeaponStateComponent NeonWeaponStateComponent = LyraCharacter.GetWeaponStateComponent();
                if(NeonWeaponStateComponent != nullptr)
                 {
                    if(CurAlpa <= 0.1)
                   {
                      NeonWeaponStateComponent.SetCurrentCrosshairVisible(false,EHiddenCrossHairSource::ItemWheel);
                   }
                 }
            }

        }
        
    }

    UNeonReticleWidgetBase GetReticleWidget()
    {
        UNeonReticleWidgetBase BackData;
        ACharacter PlayerCharacter = Gameplay::GetPlayerCharacter(0);
        if(PlayerCharacter != nullptr)
        {
            ALyraCharacter LyraCharacter = Cast<ALyraCharacter>(PlayerCharacter);
            UNeonWeaponStateComponent NeonWeaponStateComponent = LyraCharacter.GetWeaponStateComponent();
            if(NeonWeaponStateComponent != nullptr)
            {
                BackData = NeonWeaponStateComponent.GetReitcleWidget();
            }
        }
        return BackData;
    }
    
}