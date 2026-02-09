UCLASS()
class UBoxLootComponent_as : UActorComponent
{
    UPROPERTY(NotVisible, Replicated)
    int32 TempPriorityInteractAbilityID = -1;

    TWeakObjectPtr<ANeonBoxContain_as> BoxContain = nullptr;
    
    void SetOwnerBoxContain(ANeonBoxContain_as NewBoxContain)
    {
        BoxContain = NewBoxContain;
    }


    ANeonBoxContain_as GetOwnerBoxContain()
    {
        if(!BoxContain.IsValid())
        {
            Log(f"ANeonBoxContain_as.GetOwnerBoxContain BoxContain is null");
            BoxContain = Cast<ANeonBoxContain_as>(GetOwner());
        }
        return BoxContain.Get();
    }

    UFUNCTION(BlueprintEvent)
    void OnConstructionCustomCompAS()
    {

    }

    //交互后
    UFUNCTION(BlueprintEvent)
    void OnInteractInputAS(ALyraCharacter Interacter)
    {

    }

    UFUNCTION(BlueprintEvent)
    bool OpenBox(APawn ReceivingPawn)
    {
        return true;
    }


    UFUNCTION(BlueprintEvent)
    void ResponseAddItemAS(ALyraCharacter ReceivingPawn, int32 BoxIndex, int32 ItemID, int32 Amount, int32 PosIndex, EItemSourceType ItemSourceType)
    {

    }

    UFUNCTION(BlueprintEvent)
    void OnAddItemAS(ALyraCharacter ReceCharacter, int32 BoxIndex, int32 ItemID, int32 Amount)
    {

    }

    UFUNCTION(BlueprintEvent)
    void SwitchItem_BagToBox(ALyraCharacter GettingPawn, int32 BoxIndex, int32 ItemID, int32 Amount, int32 BagPosIndex, EItemSourceType ItemSourceType)
    {

    }

    UFUNCTION(BlueprintEvent)
    TArray<FBoxSpawnItemData> GetSpawnItemIDList(ALyraCharacter ReceivingPawn)
    {
        return TArray<FBoxSpawnItemData>();
    }

    UFUNCTION(BlueprintEvent)
    bool IsHasOpen()
    {
        return true;
    }
    
    void SetTempPriorityInteractAbilityID(int32 Value)
    {
        TempPriorityInteractAbilityID = Value;
    }

    UFUNCTION(BlueprintEvent)
    int32 GetCurInteractAbilityID(ALyraCharacter Interacter)
    {
        return 0;
    }

    //------------------------------------------------浮标相关-----------------------------------------------------
    //todo 暂时放这里，后面会抽出去
    UFUNCTION(BlueprintEvent)
    void ShowItemIcon()
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        OwnwerBoxContain.IsShowIconing = true;
        if( OwnwerBoxContain.bCanOpen && !IsHasOpen())
        {
            if(IsValid( OwnwerBoxContain.ShowActor))
            {
                OwnwerBoxContain.ShowActor.ShowEdgeHighLigh(true);
            }
        }
        UIndicatorDescriptor Indicator =  OwnwerBoxContain.GetIndicator();
        if(nullptr == Indicator)
        {
            OwnwerBoxContain.CreateIndicatorWidget();
        }
        else
        {   
            UUserWidget IndicatorWidget =  OwnwerBoxContain.GetIndicatorWidget();
            if(nullptr == IndicatorWidget) return;
            UBoxContainInteractHud_as ItemInteractUI = Cast<UBoxContainInteractHud_as>(IndicatorWidget);
            if(!IsValid(ItemInteractUI)) return;
            ItemInteractUI.SetPermissionId(OwnwerBoxContain.GetID(), OwnwerBoxContain);
            ItemInteractUI.ShowIcon(!OwnwerBoxContain.IsShowIcon());
            ItemInteractUI.ChangeIcon( OwnwerBoxContain.GetID(), OwnwerBoxContain);
        }
    }

    UFUNCTION(BlueprintEvent)
    void HideItemIcon()
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        OwnwerBoxContain.IsShowIconing = false;
        if(IsValid(OwnwerBoxContain.ShowActor))
        {
            OwnwerBoxContain.ShowActor.ShowEdgeHighLigh(false);
        }
        UPickContain PickContainWnd = Cast<UPickContain>(ViewUtil::GetWndBaseByWndName(GameMainWndName::PickContain));
        if(IsValid(PickContainWnd) && PickContainWnd.GetCurBoxContain() == OwnwerBoxContain)
        {
            ViewUtil::HideWnd(GameMainWndName::BagPanel);
        }
        
        DoHideItemIcon();
    }

    void DoHideItemIcon()
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        UUserWidget IndicatorWidget = OwnwerBoxContain.GetIndicatorWidget();
        if(nullptr == IndicatorWidget) return;
        UBoxContainInteractHud_as ItemInteractUI = Cast<UBoxContainInteractHud_as>(IndicatorWidget);
        if(!IsValid(ItemInteractUI)) return;
        ItemInteractUI.HideIcon();
        ItemInteractUI.EndIcon();
        //ItemInteractUI.SetVisibility(ESlateVisibility::Collapsed);
    }

    UFUNCTION(BlueprintEvent)
    void ShowInteractUI()
    {
        DoShowInteractUI();
    }

    void DoShowInteractUI()
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        UIndicatorDescriptor Indicator = OwnwerBoxContain.GetIndicator();
        if(nullptr == Indicator)
        {
            OwnwerBoxContain.CreateIndicatorWidget();
        }
        else
        {
            UUserWidget IndicatorWidget = OwnwerBoxContain.GetIndicatorWidget();
            if(nullptr == IndicatorWidget) return;
            UBoxContainInteractHud_as ItemInteractUI = Cast<UBoxContainInteractHud_as>(IndicatorWidget);
            if(!IsValid(ItemInteractUI)) return;
            ItemInteractUI.SetPermissionId(OwnwerBoxContain.GetID(), OwnwerBoxContain);
            ItemInteractUI.HideIcon();
            ItemInteractUI.ShowInteract();
            ItemInteractUI.ChangeIcon(OwnwerBoxContain.GetID(), OwnwerBoxContain);
        }
    }

    UFUNCTION(BlueprintEvent)
    void HideInteractUI()
    {   
        ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
        if (PlayerController != nullptr)
        {
             const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
            if(nullptr == ItemGlobalGameSetting)
            {
                Log(f"ANeonBoxContain_as::ActiveBoxContainInteractingAbility ItemGlobalGameSetting Is Null!!!!");
            }
            ULyraAbilitySystemComponent LyraAbilitySystemComponent =  PlayerController.GetLyraAbilitySystemComponent();
            if (nullptr != ItemGlobalGameSetting && nullptr != LyraAbilitySystemComponent)
            {
                Neon::CancelAbilitiesByWithTag(PlayerController.GetControlledPawn(), ItemGlobalGameSetting.Ability_Interact_Base);
            }
        }
        
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        UPickContain PickContainWnd = Cast<UPickContain>(ViewUtil::GetWndBaseByWndName(GameMainWndName::PickContain));
        if(IsValid(PickContainWnd) && PickContainWnd.GetCurBoxContain() == OwnwerBoxContain)
        {
            ViewUtil::HideWnd(GameMainWndName::BagPanel);
        }
        DoHideInteractUI();
    }

    void DoHideInteractUI()
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        UUserWidget IndicatorWidget = OwnwerBoxContain.GetIndicatorWidget();
        if(nullptr == IndicatorWidget) return;
        UBoxContainInteractHud_as ItemInteractUI = Cast<UBoxContainInteractHud_as>(IndicatorWidget);
        if(!IsValid(ItemInteractUI)) return;
        ItemInteractUI.HideInteract();
        ItemInteractUI.ShowIcon(!OwnwerBoxContain.IsShowIcon());
    }
};