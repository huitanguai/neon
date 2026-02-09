class UBoxContainInteractHud_as : UIndicatorUserWidget //容器箱子浮标
{
    bool IsInteract = false;
    bool IsIcon = false;
    bool IsFarIcon = true;
    TWeakObjectPtr<ANeonBoxContain> InteractItem = nullptr;

    float OutTime = 0;

    //AnimInStage2的播放速度
    UPROPERTY(Category = "Config")
    float AnimInStage2Speed = 3.0;
    UPROPERTY(Category = "Config | Icon")
    UTexture2D NormalIcon;
    UPROPERTY(Category = "Config | Icon")
    UTexture2D LockIcon;
    UPROPERTY(Category = "Config | Icon")
    UTexture2D StoneIcon;

    int32 PermissionCardId = -1;//权限卡Id

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimLoading;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimOut;

    UPROPERTY(BindWidgetAnim)
    UWidgetAnimation AnimStage2;

    UPROPERTY(BindWidget)
    UCommonActivatableWidgetSwitcher SwitcherStage;//0 浮标 1 开无锁箱 2 隐藏 3 开有锁箱

    UPROPERTY(BindWidget)
	URichTextBox TxtName;

    UPROPERTY(BindWidget)
    UImage ImgDot;

    UPROPERTY(BindWidget)
    UCommonBackBtn WBP_Search;//通用按键组件

    UPROPERTY(BindWidget)
    URichTextBox RichTextPermissions;//读取权限

    TArray<FGameplayMessageListenerHandle> HandleList;

    UFUNCTION(BlueprintOverride)
    void Construct()
    {
        FGameplayMessageListenerHandle ItemChangedHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::MessageTag_Backpack_ItemChanged, this, n"_OnItemChanged", FBackpackItemChangeMessage());
        HandleList.Add(ItemChangedHandle);
        FGameplayMessageListenerHandle BoxUnLockHandle = UGameplayMessageSubsystem::Get().RegisterListener(GameplayTags::Event_Interact_UI_UnLocked, this, n"_OnUnLockBox", FLyraVerbMessage());
        HandleList.Add(BoxUnLockHandle);
    }

    UFUNCTION(BlueprintOverride)
    void Destruct()
    {
        Log("UBoxContainInteractHud_as Destruct");
        UGameplayMessageSubsystem MessageSubsystem = UGameplayMessageSubsystem::Get();
        for(auto KeyValue : HandleList)
        {
            if(IsValid(MessageSubsystem)) MessageSubsystem.UnregisterListener(KeyValue);
        }
        HandleList.Empty();
    }
    
    //显示交互UI
    void ShowInteract()
    {
        IsInteract = true;
        _DoShowInteract();
    }

    private void _DoShowInteract()
    {
        SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        if(PermissionCardId == -1 || HasTokenConsumed())
        {
            SwitcherStage.SetActiveWidgetIndex(1);
            PlayAnimation(AnimStage2, 0, 1, EUMGSequencePlayMode::Forward, AnimInStage2Speed);
        }
        else
        {
            SwitcherStage.SetActiveWidgetIndex(3);
        }
    }

    //切换到交互UI上
    void SwitchShowInterat()
    {
        if(IsIcon) return;
        
        SwitcherStage.SetActiveWidgetIndex(1);
    }

    //隐藏交互UI
    void HideInteract()
    {
        _DoHideInteract();
    }

    private void _DoHideInteract()
    {
        IsInteract = false;
    }

    //显示箱子类型Icon
    void ShowIcon(bool IsHide = false)
    {
        IsIcon = true;
        _DoShowIcon(IsHide);
    }

    private void _DoShowIcon(bool IsHide)
    {
        if(!IsHide)
        {
            SwitcherStage.SetActiveWidgetIndex(0);
            SetBoxIcon();
        }
        else
        {
            SwitcherStage.SetActiveWidgetIndex(2);
        }
    }

    void HideIcon()
    {
        _DoHideIcon();
    }



    void EndIcon()
    {
        PlayAnimation(AnimOut,0, 1, EUMGSequencePlayMode::Forward, 1.0, true);
        System::SetTimer(this, "_DelayHideIcon", OutTime, false);
    }

    UFUNCTION()
    private void _DelayHideIcon()
    {
        SetVisibility(ESlateVisibility::Collapsed);
        if(InteractItem.IsValid())
        {
            InteractItem.Get().FreeIndicator();
        }
    }

    private void _DoHideIcon()
    {
        IsIcon = false;
    }

    //TODO 设置宝箱Icon显示
    void SetBoxIcon()
    {
        if(PermissionCardId == -1)
        {
            ImgDot.SetBrushFromSoftTexture(NormalIcon);
        }
        else
        {
            ImgDot.SetBrushFromSoftTexture(LockIcon);;
        }
    }

    //个人 + 共享宝箱开箱名
    void ChangeIcon(int32 ItemID,  ANeonItemInteractBase NewItemInteract)
    {
        InteractItem = Cast<ANeonBoxContain>(NewItemInteract);
        FBoxContainData ItemData = FBoxContainData();
        bool HasGet = Neon::GetFBoxContainDataByID( ItemID, ItemData);
        if(!HasGet) return;
        TxtName.SetText(ItemData.Name);

        SetLockName(ItemData);
    }

    //死亡掉落宝箱名
    void SetTxtName(FString OwnerPlayerName, FLinearColor OwnerPlayerColor)
    {
        FText OtherPlayerDropBoxText = NeonL10N::GetCodeText("OtherPlayerDropBox");
        FString HexString = OwnerPlayerColor.ToFColor(true).ToHex();
        FString NameStr = f"<span color=\"#{HexString}\">{OwnerPlayerName}</>{OtherPlayerDropBoxText.ToString()}";
        TxtName.SetText(FText::FromString(NameStr));
    }
    
    //有锁宝箱名
    void SetLockName(FBoxContainData ItemData)
    {
        WBP_Search.SetName(ItemData.Name);
        
        SetPermissionShow();
    }


    void SetPermissionShow()
    {
        //是否有钥匙卡开启宝箱
        bool bHasPermission = HasPermissionOpenBox();
        WBP_Search.Button.SetIsEnabled(true);
        if(!bHasPermission)
        {
            FText ItemName = DTConfigUtil::GetItemCfgByID(PermissionCardId).Name;
            FString ItemNameStr = f"<span color=\"#b3b3b3ff\">{ItemName}</>";
            FText TxtStr = FText::Format(NeonL10N::GetCodeText("NeedItemPermission"), FText::FromString(ItemNameStr));
            RichTextPermissions.SetText(TxtStr);
        }
        else
        {
            int32 CurUseCount = GetPermissionCanUseCount();
            int32 MaxUseCount = GetPermissionMaxUseCount();
            FString MaxUseCountStr = f"<span color=\"#b3b3b3ff\">{MaxUseCount}</>";
            FText TxtStr = FText::Format(NeonL10N::GetCodeText("ReadPermissionInProgress"), CurUseCount, FText::FromString(MaxUseCountStr));//TODO 读取进度 or 耐久度消耗
            RichTextPermissions.SetText(TxtStr);
        }
    }

    //设置权限卡Id
    void SetPermissionId(int32 ItemId, ANeonBoxContain_as InBoxContain)
    {
        InteractItem = Cast<ANeonBoxContain>(InBoxContain);
        FBoxContainData ItemData = FBoxContainData();
        bool HasGet = Neon::GetFBoxContainDataByID(ItemId, ItemData);
        if(!HasGet)
        {
            return;
        }

        PermissionCardId = ItemData.PermissionCardId;
    }

    //获取宝箱对应的权限卡Id
    int32 GetPermissionId()
    {
       return PermissionCardId;
    }

    //是否有权限卡
    bool HasPermissionOpenBox()
    {
        if(PermissionCardId == -1) return false;
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent !=nullptr)
        {
            int32 ItemNum = BackpackComponent.GetTotalQuantityByItemID(PermissionCardId, EItemSourceType::None);
            return ItemNum > 0;
        }

        return false;
    }

    //箱子是否有Token组件且是否解锁
    bool HasTokenConsumed()
    {
        if(InteractItem.Get() == nullptr) return false;

        UTokenConsumptionComponent_AS TokenConsumComponent = InteractItem.Get().GetComponentByClass(UTokenConsumptionComponent_AS);
        if(TokenConsumComponent !=nullptr)
        {
            return !TokenConsumComponent.bIsLocked;
        }

        return false;
    }

    //获取权限卡剩余权限次数
    int32 GetPermissionCanUseCount()
    {
        if(PermissionCardId == -1) return 0;
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent !=nullptr)
        {
            int32 CanUseCount = BackpackComponent.GetTotalDuraitityByItemID(PermissionCardId, EItemSourceType::None);
            return CanUseCount;
        }

        return 0;
    }   

    //获取权限卡最大使用次数
    int32 GetPermissionMaxUseCount()
    {
        if(PermissionCardId == -1) return 0;
        UBackpackComponent BackpackComponent = BagUtil::GetBackpackComponent(BagUtil::GetLyraPlayerState());
        if(BackpackComponent !=nullptr)
        {
            int32 ItemNum = BackpackComponent.GetTotalQuantityByItemID(PermissionCardId, EItemSourceType::None);
            FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(PermissionCardId);

            return ItemNum * ItemCfg.MaxDurability;
        }

        return 0;
    }

    UFUNCTION(BlueprintOverride)
    void BindIndicator(UIndicatorDescriptor Indicator)
    {
           
        ANeonBoxContain BoxContain = Cast<ANeonBoxContain>(Indicator.GetDataObject());
        if(nullptr == BoxContain) return;
        OnbindIndicator();
        BoxContain.OnCreateIndicatorWidget(this);
    }

    UFUNCTION(BlueprintOverride)
    void UnbindIndicator(const UIndicatorDescriptor Indicator)
    {
        OnUnbindIndicator();
    }
    
    UFUNCTION()
    void OnbindIndicator()
    {
        StopAnimation(AnimOut);
        SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        OutTime = AnimOut.GetEndTime() - AnimOut.GetStartTime();
    }

    UFUNCTION()
    void OnUnbindIndicator()
    {
        SwitcherStage.SetActiveWidgetIndex(0);
        SwitcherStage.SetRenderOpacity(1.0);
        SetVisibility(ESlateVisibility::Collapsed);
        IsIcon = false;
        IsFarIcon = true;
        IsInteract = false;
        PermissionCardId = -1;
    }

    //开箱动画
    void StartReadBar(float ReadbarTime)
    {
        float AnimTime = AnimLoading.GetEndTime() - AnimLoading.GetStartTime();
        float AnimSpeed = AnimTime / ReadbarTime;
        PlayAnimation(AnimLoading, 0, 1, EUMGSequencePlayMode::Forward, AnimSpeed, true);
    }

    //结算开箱动画
    void EndReadBar()
    {
        StopAnimation(AnimLoading);
    }

    //TODO 有锁箱子开箱动画
    void StartReadBar_Lock(float ReadBarTime)
    {

    }

    //TODO 结束有锁箱子动画
    void EndReadBar_Lock()
    {

    }

    UFUNCTION()
    private void _OnItemChanged(FGameplayTag Channel, FBackpackItemChangeMessage& Payload)
    {
        Log(f"UBoxContainInteractHud_as _OnItemChanged Channel:{Channel.GetTagName()} ItemID:{Payload.ItemID}");
        if(Payload.BackpackComponent.GetOwner() == BagUtil::GetLyraPlayerState() && Payload.ItemID == PermissionCardId)
        {
            SetPermissionShow();
            Log(f"UBoxContainInteractHud_as _OnItemChanged");
        };
    }

    UFUNCTION()
    private void _OnUnLockBox(FGameplayTag GameTag,FLyraVerbMessage Message)
    {
        UTokenConsumptionComponent_AS TokenConsumComponent = Cast<UTokenConsumptionComponent_AS>(Message.Instigator);
        if(TokenConsumComponent != nullptr && !TokenConsumComponent.GetIsLocked() && PermissionCardId > 0)
        {
           SwitchShowInterat();
        }
    }

};