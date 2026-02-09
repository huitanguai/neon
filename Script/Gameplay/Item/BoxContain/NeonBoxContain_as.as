class ANeonBoxContain_as : ANeonBoxContain
{
    // 激活容器的ID
    UPROPERTY(EditAnywhere, DisplayName = "ActorId",Category = "config")
	int32 ActivationID = -1;

    //是否能打开
    UPROPERTY(NotVisible, Replicated, ReplicatedUsing = OnRep_bCanOpen)
    bool bCanOpen = true;

    FGameplayMessageListenerHandle ActivationEventHandle;

    bool IsShowIconing = false;

    bool IsCloseNotOpenover = true;

    TWeakObjectPtr<UBoxLootComponent_as>  BoxLootComponentWeakPtr = nullptr;

    UFUNCTION(BlueprintOverride)
    void BeginPlayAS()
    {
        if (GetWorld().GetNetMode() != ENetMode::NM_Client)
        {
            if(ActivationID < 0)
            {
                bCanOpen = true;
                OnRandomSpawnItemIDList();
            }
            else
            {
                bCanOpen = false;
                CreateTaskItemActorComponent();
            }
        }
    }

    void SetActivationID(int32 Value)
    {
        if(ActivationID < 0 && Value > 0)
        {   
            bCanOpen = false;
            ActivationID = Value;
            CreateTaskItemActorComponent();
        }
    }

    UFUNCTION(BlueprintOverride)
    void OnConstructionCustomCompAS()
    {
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr == BoxLootComponent)
        {
            return;
        }
        BoxLootComponent.OnConstructionCustomCompAS();
    }

    void CreateTaskItemActorComponent()
    {
        UNeonTaskItemActorComponent TaskItemComponent = this.CreateComponent(UNeonTaskItemActorComponent);
        if(nullptr == TaskItemComponent) return;
        TaskItemComponent.SetTaskItemState(ETaskItemState::State1); 
    }

    void SetBoxLootComponent(UBoxLootComponent_as InComponent)
    {
        BoxLootComponentWeakPtr = InComponent;
    }

    UBoxLootComponent_as GetBoxLootComponent()
    {
        if(BoxLootComponentWeakPtr.IsValid())
        {
            return BoxLootComponentWeakPtr.Get();
        }
        BoxLootComponentWeakPtr =  GetComponentByClass(UBoxLootComponent_as);
        return BoxLootComponentWeakPtr.Get();
    }
    
    UFUNCTION(BlueprintOverride)
    bool CheckInteractAS(APawn ReceivingPawn)
    {

        ALyraCharacter ReceivingCharacter = Cast<ALyraCharacter>(ReceivingPawn);
        if(nullptr == ReceivingCharacter) return false;
        if(!CheckByInteractConditions(ReceivingCharacter, GetInteractAction()))
        {   
            return false;
        }
        if(!CheckByInteractConditions(ReceivingCharacter, GetDynamicInteractAction()))
        {   
            return false;
        }
        return true;
    }

    UFUNCTION(BlueprintOverride)
    void OnInteractInputAS(ALyraCharacter Interacter)
    {
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr == BoxLootComponent)
        {
            return;
        }
        BoxLootComponent.OnInteractInputAS(Interacter);
    }

    UFUNCTION(BlueprintOverride)
    bool OpenBox(APawn ReceivingPawn)
    {
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr == BoxLootComponent)
        {
            return false;
        }
       return BoxLootComponent.OpenBox(ReceivingPawn);
    }

    //宝箱->背包
    UFUNCTION(BlueprintOverride)
    void ResponseAddItemAS(ALyraCharacter ReceivingPawn, int32 BoxIndex, int32 ItemID, int32 Amount, int32 PosIndex, EItemSourceType ItemSourceType)
    {
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr == BoxLootComponent)
        {
            return;
        }
        BoxLootComponent.ResponseAddItemAS(ReceivingPawn, BoxIndex, ItemID, Amount, PosIndex, ItemSourceType);
    }

    UFUNCTION(BlueprintOverride)
    void OnAddItemAS(ALyraCharacter ReceCharacter, int32 BoxIndex, int32 ItemID, int32 Amount)
    {   
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr == BoxLootComponent)
        {
            return;
        }
        BoxLootComponent.OnAddItemAS(ReceCharacter, BoxIndex, ItemID, Amount);
    }

    UFUNCTION()
    void SwitchItem_BagToBox(ALyraCharacter GetCharacter, int32 BoxIndex, int32 AddItemID, int32 Amount, int32 BagPosIndex, EItemSourceType ItemSourceType)
    {
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr == BoxLootComponent)
        {
            return;
        }
        BoxLootComponent.SwitchItem_BagToBox(GetCharacter, BoxIndex, AddItemID, Amount, BagPosIndex, ItemSourceType);
    }


    //获得宝箱容器的道具列表
    UFUNCTION(BlueprintOverride)
    TArray<FBoxSpawnItemData> GetSpawnItemIDList(ALyraCharacter ReceivingPawn)
    {
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr == BoxLootComponent)
        {
            return TArray<FBoxSpawnItemData>();
        }
        return BoxLootComponent.GetSpawnItemIDList(ReceivingPawn);
    }

    UFUNCTION()
    void OnRep_bCanOpen()
    {   
        IsReadyBeInteract = bCanOpen;
        if(!IsValid(ShowActor)) return;
        if(!bCanOpen ||(IsShowIconing && bCanOpen))
        {
            ShowActor.ShowEdgeHighLigh(bCanOpen);
        }
    }


    UFUNCTION(BlueprintEvent)
    void OnRandomSpawnItemIDList()
    {
    }

    bool IsHasOpen()
    {
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr == BoxLootComponent)
        {
            return false;
        }
       return BoxLootComponent.IsHasOpen();
    }

    bool IsShowIcon()
    {
        if(IsHasOpen())
        {
            return false;
        }
        FBoxContainData BoxContainData = FBoxContainData();
        if(!Neon::GetFBoxContainDataByID( GetID(), BoxContainData))
        {
            return false;
        }
        if(!BoxContainData.IndicatorIsShowIcon)
        {
            return false;
        }
        return true;
    }

//------------------------------------------------浮标相关-----------------------------------------------------
    UFUNCTION(BlueprintOverride)
    void ShowItemIcon()
    {
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr == BoxLootComponent)
        {
            return;
        }
        BoxLootComponent.ShowItemIcon();
    }

    UFUNCTION(BlueprintOverride)
    void HideItemIcon()
    {
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr == BoxLootComponent)
        {
            return;
        }
        BoxLootComponent.HideItemIcon();
    }

    UFUNCTION(BlueprintOverride)
    void ShowInteractUI()
    {
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr == BoxLootComponent)
        {
            return;
        }
        BoxLootComponent.ShowInteractUI();
    }

    UFUNCTION(BlueprintOverride)
    void HideInteractUI()
    {       
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr == BoxLootComponent)
        {
            return;
        }
        BoxLootComponent.HideInteractUI();
    }

    UFUNCTION(BlueprintOverride)
    void StartReadBar(float ReadBarTime)
    {
        UIndicatorDescriptor Indicator = GetIndicator();
        if(nullptr == Indicator)
        {
            CreateIndicatorWidget();
        }
        else
        {
            UUserWidget IndicatorWidget = GetIndicatorWidget();
            if(nullptr == IndicatorWidget) return;
            UBoxContainInteractHud_as ItemInteractUI = Cast<UBoxContainInteractHud_as>(IndicatorWidget);
            if(!IsValid(ItemInteractUI)) return;
            ItemInteractUI.StartReadBar(ReadBarTime);
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndReadBar()
    {
        UIndicatorDescriptor Indicator =  GetIndicator();
        if(nullptr == Indicator)
        {
            CreateIndicatorWidget();
        }
        else
        {
            UUserWidget IndicatorWidget = GetIndicatorWidget();
            if(nullptr == IndicatorWidget) return;
            UBoxContainInteractHud_as ItemInteractUI = Cast<UBoxContainInteractHud_as>(IndicatorWidget);
            if(!IsValid(ItemInteractUI)) return;
            ItemInteractUI.EndReadBar();
        }
    }


    UFUNCTION(BlueprintOverride)
    int32 GetActorLocationIdAs() const
    {
        return ActivationID;
    }

    UFUNCTION(BlueprintOverride, Meta=(nosupercall))
    void OnStateChanged()
    {
        UNeonTaskItemActorComponent	TaskItemComponent = this.GetComponentByClass(UNeonTaskItemActorComponent);
        if (!IsValid(TaskItemComponent))
        {
            return;
        }
        ETaskItemState TaskItemState = TaskItemComponent.GetTaskItemState();
        switch(TaskItemState)
        {
            case ETaskItemState::State1:
            break;
			case ETaskItemState::State2:    //目前规定状态2是激活
            {
                bCanOpen = true;
                ENetMode NetMode = GetWorld().GetNetMode();
                if(NetMode < ENetMode::NM_Client && NetMode != ENetMode::NM_DedicatedServer)
                {
                    OnRep_bCanOpen();
                }
            }
			break;
			case ETaskItemState::State3:    //目前规定状态3是关闭
			{
                bCanOpen = false;
                ENetMode NetMode = GetWorld().GetNetMode();
                if(NetMode < ENetMode::NM_Client && NetMode != ENetMode::NM_DedicatedServer)
                {
                    OnRep_bCanOpen();
                }
            }
			break;
			case ETaskItemState::State4:
			break;
			case ETaskItemState::State5:
			break;
            case ETaskItemState::State6:
			break;
            case ETaskItemState::State7:
			break;
            case ETaskItemState::State8:
			break;
            default:
            break;
        }
    }

    void ActiveBoxContainInteractingAbility(APawn ReceivingPawn)
    {
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr != BoxLootComponent)
        {
            BoxLootComponent.DoHideInteractUI();
            BoxLootComponent.DoHideItemIcon();
        }

        const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr == ItemGlobalGameSetting)
        {
            Log(f"ANeonBoxContain_as::ActiveBoxContainInteractingAbility ItemGlobalGameSetting Is Null!!!!");
            return;
        }
        Neon::TryActiveInteract(ReceivingPawn, ItemGlobalGameSetting.TriggerTag_Interacting_Base, EInteractType::BoxContain, GetID(), GetInstanceIndex(), GetInteractingAbilityID());
    }

    void CancelBoxContainInteractingAbility(APawn ReceivingPawn)
    {
        UBoxLootComponent_as BoxLootComponent = GetBoxLootComponent();
        if(nullptr != BoxLootComponent)
        {
            BoxLootComponent.DoShowInteractUI();
        }
        const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr == ItemGlobalGameSetting)
        {
            Log(f"ANeonBoxContain_as::CancelBoxContainInteractingAbility ItemGlobalGameSetting Is Null!!!!");
            return;
        }
        Neon::CancelAbilitiesByWithTag(ReceivingPawn, ItemGlobalGameSetting.Ability_Interacting_Base);
    }


    void SetIsCloseNotOpenover(bool value)
    {
        IsCloseNotOpenover = value;
    }
}