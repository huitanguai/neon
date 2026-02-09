UCLASS()
class UBoxDeathDropComponent_as : UBoxLootComponent_as
{
    //是否打开过
    UPROPERTY(NotVisible, Replicated, ReplicatedUsing = OnRep_bHasOpen)
    bool bHasOpen = false;

    //生成的道具ID列表
    UPROPERTY(NotVisible, Replicated, ReplicatedUsing = OnRep_DeathDropItemIDList)
    protected TArray<FBoxSpawnItemData> DeathDropItemIDList;

    UPROPERTY(NotVisible, Replicated, ReplicatedUsing = OnRep_OwnerPlayerUID)
    int64 OwnerPlayerUID = -1;

    FString OwnerPlayerName = "";

    FLinearColor OwnerPlayerColor;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        SetIsReplicated(true);
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
       DeathDropItemIDList.Empty();
    }

    UFUNCTION(BlueprintOverride)
    void OnConstructionCustomCompAS()
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        ENetMode NetMode = GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_DedicatedServer) return;
        if(!IsValid(OwnwerBoxContain.ShowActor)) return;
        if(!OwnwerBoxContain.bCanOpen ||(OwnwerBoxContain.IsShowIconing && OwnwerBoxContain.bCanOpen))
        {
            OwnwerBoxContain.ShowActor.ShowEdgeHighLigh(OwnwerBoxContain.bCanOpen);
        }
        if(bHasOpen)
        {
            OwnwerBoxContain.ShowActor.ShowOpenEndBox();
        }
    }

    //交互后
    UFUNCTION(BlueprintOverride)
    void OnInteractInputAS(ALyraCharacter Interacter)
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }

        ALyraPlayerState SLPS = Interacter.GetLyraPlayerState();
        if(!IsValid(SLPS)) return;
        int64 PlayerUID = SLPS.GetPlayerUID();
        if(PlayerUID != OwnerPlayerUID) return;

        // if(IsValid(ShowActor))
        // {
        //     ShowActor.ShowOpenBox();
        // }
        const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr == ItemGlobalGameSetting)
        {
            Log(f"UUBoxDeathDropComponent_as::OnInteractInputAS ItemGlobalGameSetting Is Null!!!!");
            return;
        }

        int32 CurInteractAbilityID = GetCurInteractAbilityID(Interacter);
        Neon::TryActiveInteract(Interacter, ItemGlobalGameSetting.TriggerTag_Interact_Base, EInteractType::BoxContain, OwnwerBoxContain.GetID(), OwnwerBoxContain.GetInstanceIndex(), CurInteractAbilityID);
    }

    UFUNCTION(BlueprintOverride)
    bool OpenBox(APawn ReceivingPawn)
    {
        ALyraCharacter LC = Cast<ALyraCharacter>(ReceivingPawn);
        if(!IsValid(LC)) return false;
        ALyraPlayerState SLPS = LC.GetLyraPlayerState();
        if(!IsValid(SLPS)) return false;
        int64 PlayerUID = SLPS.GetPlayerUID();
        if(PlayerUID != OwnerPlayerUID) return false;
        
        bool IsFirst = !bHasOpen;

        ENetMode NetMode = GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_DedicatedServer)
        {
            bHasOpen = true;
        }
        else if(!bHasOpen)
        {
             bHasOpen = true;
             OnRep_bHasOpen();
        }
        
        if(NetMode != ENetMode::NM_DedicatedServer)
        {
            BoxContainOpenBag(IsFirst);
        }
        return true;
    }

    UFUNCTION(BlueprintOverride)
    void ResponseAddItemAS(ALyraCharacter ReceivingPawn, int32 BoxIndex, int32 ItemID, int32 Amount, int32 PosIndex, EItemSourceType ItemSourceType)
    {
        if(!DeathDropItemIDList.IsValidIndex(BoxIndex))
        {
            Log(f"UUBoxDeathDropComponent_as.ResponseAddItemAS BoxIndex = {BoxIndex} ItemID = {ItemID}  Amount = {Amount} is not have");
            return;
        }   
        if(DeathDropItemIDList[BoxIndex].ItemNum <= 0)
        {
            Log(f"UUBoxDeathDropComponent_as.ResponseAddItemAS BoxIndex = {BoxIndex} ItemID = {ItemID}  Amount = {Amount} ItemNum is 0");
            return;
        }
        
        DeathDropItemIDList[BoxIndex].ItemNum = 0;

        if(!IsValid(ReceivingPawn)) return;
        UBackpackComponent BackpackComponent = Cast<UBackpackComponent>(ReceivingPawn.GetBackpackComponent());
        if(!IsValid(BackpackComponent)) return;
        if(PosIndex < 0 || BackpackComponent.HasItemInSlotIndex(ItemID, PosIndex,  ItemSourceType))
        {
            BackpackComponent.AddItemEntryByID(ItemID, Amount, EInventoryChangeReason::None);
        }
        else
        {
            BackpackComponent.AddItemToInventoryByID(ItemID, Amount, PosIndex, EInventoryChangeReason::None, ItemSourceType);
        }

        if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
             OnRep_DeathDropItemIDList();
        }
    }

    UFUNCTION(BlueprintOverride)
    void SwitchItem_BagToBox(ALyraCharacter GettingPawn, int32 BoxIndex, int32 AddItemID, int32 Amount, int32 BagPosIndex, EItemSourceType ItemSourceType)
    {
        if(!DeathDropItemIDList.IsValidIndex(BoxIndex))
        {
            Log(f"UUBoxDeathDropComponent_as.SwitchItem_BagToBox BoxIndex = {BoxIndex} ItemID = {AddItemID}  Amount = {Amount} is not have");
            return;
        }   
        
        if(!IsValid(GettingPawn)) return;
        UBackpackComponent BackpackComponent = Cast<UBackpackComponent>(GettingPawn.GetBackpackComponent());
        if(!IsValid(BackpackComponent)) return;
        
        FBoxSpawnItemData ReplacedBoxItem = DeathDropItemIDList[BoxIndex];
        if(ReplacedBoxItem.ItemNum > 0 && ReplacedBoxItem.ItemID > 0)
        {
            if(BagPosIndex < 0 || BackpackComponent.HasItemInSlotIndex(ReplacedBoxItem.ItemID, BagPosIndex,  ItemSourceType))
            {
                BackpackComponent.AddItemEntryByID(ReplacedBoxItem.ItemID, ReplacedBoxItem.ItemNum, EInventoryChangeReason::None, ItemSourceType);
            }
            else
            {
                BackpackComponent.AddItemToInventoryByID(ReplacedBoxItem.ItemID, ReplacedBoxItem.ItemNum, BagPosIndex, EInventoryChangeReason::None, ItemSourceType);
            }
        }
        
        DeathDropItemIDList[BoxIndex].ItemID = AddItemID;
        DeathDropItemIDList[BoxIndex].ItemNum = Amount;

        if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
             OnRep_DeathDropItemIDList();
        }
    }

    UFUNCTION()
    protected void OnRep_DeathDropItemIDList()
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        FBoxContainChangeMessage Message;
        Message.BoxContain = OwnwerBoxContain;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::ItemTag_BoxContain_Change, Message);
    }

    UFUNCTION()
    void OnRep_bHasOpen()
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        if(!IsValid(OwnwerBoxContain.ShowActor)) return;
        OwnwerBoxContain.ShowActor.ShowOpenBox();
        OwnwerBoxContain.ShowActor.ShowEdgeHighLigh(false);
    }

    void BoxContainOpenBag(bool IsFirst)
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        BagUtil::OpenBag();
        UPickContainWndData WndData = Cast<UPickContainWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::PickContain));
        WndData.SpawnItemIDList = DeathDropItemIDList;
        WndData.BoxContain = OwnwerBoxContain;
        WndData.IsFirst = IsFirst;
        ViewUtil::ShowWnd(GameMainWndName::PickContain);
    }

    UFUNCTION()
    protected void OnRep_OwnerPlayerUID()
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        AGameStateBase GameState = Gameplay::GetGameState();
        for(APlayerState i : GameState.PlayerArray)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(i);
            if(!IsValid(LPS)) continue;
            if(LPS.GetPlayerUID() != OwnerPlayerUID) continue;
            OwnerPlayerName = LPS.GetPlayerName();
            OwnerPlayerColor = LPS.GetPlayerNameColor();
        }

        //客户端广播玩家死亡掉落事件
        FPlayerDeathDropMessage Message;
		Message.PlayerUID = OwnerPlayerUID;
		Message.DeathDropPosition = OwnwerBoxContain.GetActorLocation();
		UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::MessageTag_PlayerDeathDrop_Box, Message);
    }

    //获得宝箱容器的道具列表
    UFUNCTION(BlueprintOverride)
    TArray<FBoxSpawnItemData> GetSpawnItemIDList(ALyraCharacter ReceivingPawn)
    {
         return DeathDropItemIDList;
    }

    void AddItemToDeathDropBox(int32 ItemID, int32 ItemNum)
    {
        FBoxSpawnItemData temp;
        temp.ItemID = ItemID;
        temp.ItemNum = ItemNum;
        DeathDropItemIDList.Add(temp);
    }

    void SetOwnerInfo(int64 InOwnerPlayerUID)
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        OwnerPlayerUID = InOwnerPlayerUID;

        //服务器广播玩家死亡掉落事件
        FPlayerDeathDropMessage Message;
		Message.PlayerUID = OwnerPlayerUID;
		Message.DeathDropPosition = OwnwerBoxContain.GetActorLocation();
		UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::MessageTag_PlayerDeathDrop_Box, Message);
    }

    void UpdateOwnerInfo()
    {
        if(OwnerPlayerName != "")
        {
            return;
        }
        AGameStateBase GameState = Gameplay::GetGameState();
        for(APlayerState i : GameState.PlayerArray)
        {
            ALyraPlayerState LPS = Cast<ALyraPlayerState>(i);
            if(!IsValid(LPS)) continue;
            if(LPS.GetPlayerUID() != OwnerPlayerUID) continue;
            OwnerPlayerName = LPS.GetPlayerName();
            OwnerPlayerColor = LPS.GetPlayerNameColor();
        }
    }

    UFUNCTION(BlueprintOverride)
    int32 GetCurInteractAbilityID(ALyraCharacter Interacter)
    {
        if(TempPriorityInteractAbilityID > 0)
        {
            return TempPriorityInteractAbilityID;
        }

        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return -1;
        }
        int32 CurInteractAbilityID = OwnwerBoxContain.GetFirstInteractAbilityID();
                
        if(bHasOpen)
        {
            CurInteractAbilityID = OwnwerBoxContain.GetInteractAbilityID();
        }

        return CurInteractAbilityID;
    }

//------------------------------------------------浮标相关-----------------------------------------------------
    UFUNCTION(BlueprintOverride)
    void ShowItemIcon()
    {
        Super::ShowItemIcon();
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        UIndicatorDescriptor Indicator = OwnwerBoxContain.GetIndicator();
        if(nullptr != OwnwerBoxContain)
        {
            UUserWidget IndicatorWidget = OwnwerBoxContain.GetIndicatorWidget();
            if(nullptr == IndicatorWidget) return;
            UBoxContainInteractHud_as ItemInteractUI = Cast<UBoxContainInteractHud_as>(IndicatorWidget);
            if(!IsValid(ItemInteractUI)) return;
            ACharacter ChooseCharacter = Gameplay::GetPlayerCharacter(0);
            ALyraCharacter LCharacter = Cast<ALyraCharacter>(ChooseCharacter);
            if(!IsValid(LCharacter)) return;
            ALyraPlayerState SLPS = LCharacter.GetLyraPlayerState();
            if(!IsValid(SLPS)) return;
            int64 PlayerUID = SLPS.GetPlayerUID();
            if(PlayerUID == OwnerPlayerUID) return;
            UpdateOwnerInfo();
            ItemInteractUI.SetTxtName(OwnerPlayerName, OwnerPlayerColor);
        }
    }

    UFUNCTION(BlueprintOverride)
    void ShowInteractUI()
    {
        Super::ShowInteractUI();
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        UIndicatorDescriptor Indicator = OwnwerBoxContain.GetIndicator();
        if(nullptr != OwnwerBoxContain)
        {
            UUserWidget IndicatorWidget = OwnwerBoxContain.GetIndicatorWidget();
            if(nullptr == IndicatorWidget) return;
            UBoxContainInteractHud_as ItemInteractUI = Cast<UBoxContainInteractHud_as>(IndicatorWidget);
            if(!IsValid(ItemInteractUI)) return;
            ACharacter ChooseCharacter = Gameplay::GetPlayerCharacter(0);
            ALyraCharacter LCharacter = Cast<ALyraCharacter>(ChooseCharacter);
            if(!IsValid(LCharacter)) return;
            ALyraPlayerState SLPS = LCharacter.GetLyraPlayerState();
            if(!IsValid(SLPS)) return;
            int64 PlayerUID = SLPS.GetPlayerUID();
            if(PlayerUID == OwnerPlayerUID) return;
            UpdateOwnerInfo();
            ItemInteractUI.SetTxtName(OwnerPlayerName, OwnerPlayerColor);
        }
    }
};