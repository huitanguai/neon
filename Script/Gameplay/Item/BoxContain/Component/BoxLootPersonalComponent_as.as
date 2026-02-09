UCLASS()
class UBoxLootPersonalComponent_as : UBoxLootComponent_as
{
    
    TMap<int64, int32> SearchMap;

    //生成的道具ID列表
    UPROPERTY(NotVisible, Replicated, ReplicatedUsing = OnRep_SpawnWithIDItemIDList)
    TArray<FBoxSpawnWithIDItemDatas> SpawnWithIDItemIDList;

    UPROPERTY(NotVisible, Replicated, ReplicatedUsing = OnRep_OPenPlayerUIDList)
    TArray<int64> OPenPlayerUIDList;

        //是否打开过
    bool bHasOpen = false;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        SetIsReplicated(true);
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
       SpawnWithIDItemIDList.Empty();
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
        
        const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr == ItemGlobalGameSetting)
        {
            Log(f"UBoxLootPersonalComponent_as::OnInteractInputAS ItemGlobalGameSetting Is Null!!!!");
            return;
        }
        int32 CurInteractAbilityID = GetCurInteractAbilityID(Interacter);
        Neon::TryActiveInteract(Interacter, ItemGlobalGameSetting.TriggerTag_Interact_Base, EInteractType::BoxContain, OwnwerBoxContain.GetID(), OwnwerBoxContain.GetInstanceIndex(), CurInteractAbilityID);
    }

    UFUNCTION(BlueprintOverride)
    bool OpenBox(APawn ReceivingPawn)
    {   
        ALyraCharacter ReceivingCharacter = Cast<ALyraCharacter>(ReceivingPawn);
        ALyraPlayerState SLPS = ReceivingCharacter.GetLyraPlayerState();
        int64 PlayerUID = SLPS.GetPlayerUID();

        bool IsFirst = false;
        ENetMode NetMode = GetWorld().GetNetMode();
        if(NetMode == ENetMode::NM_DedicatedServer)
        {
            if(!IsOpened(PlayerUID))
            {
                IsFirst = true;
                OPenPlayerUIDList.Add(PlayerUID);
            }
        }
        else
        {
            if(!IsOpened(PlayerUID))
            {
                IsFirst = true;
                TArray<int64> LastOPenPlayerUIDList = OPenPlayerUIDList;
                OPenPlayerUIDList.Add(PlayerUID);
                OnRep_OPenPlayerUIDList(LastOPenPlayerUIDList);
            }
        }
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return false;
        }
        
        if(NetMode != ENetMode::NM_DedicatedServer)
        {

            BoxContainOpenBag(PlayerUID, IsFirst);
            OwnwerBoxContain.ActiveBoxContainInteractingAbility(ReceivingPawn);
        }
        
        return true;
    }

    UFUNCTION(BlueprintOverride)
    void ResponseAddItemAS(ALyraCharacter ReceivingPawn, int32 BoxIndex, int32 ItemID, int32 Amount, int32 PosIndex, EItemSourceType ItemSourceType)
    {
        ALyraPlayerState SLPS = ReceivingPawn.GetLyraPlayerState();
        int64 PlayerUID = SLPS.GetPlayerUID();
        if(!SearchMap.Contains(PlayerUID)) 
        {
            Log(f"UBoxLootPersonalComponent_as.ResponseAddItemAS BoxIndex = {BoxIndex} ItemID = {ItemID}  Amount = {Amount} PlayerUID = {PlayerUID} is not have item");
            return;
        }
        int32 index = SearchMap[PlayerUID];
        if(!SpawnWithIDItemIDList.IsValidIndex(index))
        {
            Log(f"UBoxLootPersonalComponent_as.ResponseAddItemAS SpawnWithIDItemIDList has not PlayerUID = {PlayerUID} index = {index}");
            return;
        }
       
        if(!SpawnWithIDItemIDList[index].SpawnItemIDList.IsValidIndex(BoxIndex))
        {
            Log(f"UBoxLootPersonalComponent_as.ResponseAddItemAS BoxIndex = {BoxIndex} ItemID = {ItemID}  Amount = {Amount} is not have");
            return;
        }   
        if(SpawnWithIDItemIDList[index].SpawnItemIDList[BoxIndex].ItemNum <= 0)
        {
            Log(f"UBoxLootPersonalComponent_as.ResponseAddItemAS BoxIndex = {BoxIndex} ItemID = {ItemID}  Amount = {Amount} ItemNum is 0");
            return;
        }

        if(!IsValid(ReceivingPawn)) return;
        UBackpackComponent BackpackComponent = Cast<UBackpackComponent>(ReceivingPawn.GetBackpackComponent());
        if(!IsValid(BackpackComponent)) return;

        int32 CurItemID = SpawnWithIDItemIDList[index].SpawnItemIDList[BoxIndex].ItemID;
        int32 CurItemNum = SpawnWithIDItemIDList[index].SpawnItemIDList[BoxIndex].ItemNum;
        SpawnWithIDItemIDList[index].SpawnItemIDList[BoxIndex].ItemNum = 0;
        if(PosIndex < 0 || BackpackComponent.HasItemInSlotIndex(ItemID, PosIndex,  ItemSourceType))
        {
            BackpackComponent.AddItemEntryByID(CurItemID, CurItemNum, EInventoryChangeReason::None);
        }
        else
        {
            BackpackComponent.AddItemToInventoryByID(CurItemID, CurItemNum, PosIndex, EInventoryChangeReason::None, ItemSourceType);
        }
    }


    UFUNCTION(BlueprintOverride)
    void OnAddItemAS(ALyraCharacter ReceCharacter, int32 BoxIndex, int32 ItemID, int32 Amount)
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        ALyraPlayerState SLPS = ReceCharacter.GetLyraPlayerState();
        int64 PlayerUID = SLPS.GetPlayerUID();
        if(!SearchMap.Contains(PlayerUID)) 
        {
            Log(f"UBoxLootPersonalComponent_as.OnAddItemAS BoxIndex = {BoxIndex} ItemID = {ItemID}  Amount = {Amount} PlayerUID = {PlayerUID} is not have item");
            return;
        }   
        int32 index = SearchMap[PlayerUID];
        if(!SpawnWithIDItemIDList.IsValidIndex(index))
        {
            Log(f"UBoxLootPersonalComponent_as.OnAddItemAS SpawnWithIDItemIDList has not PlayerUID = {PlayerUID} index = {index}");
            return;
        }

        if(!SpawnWithIDItemIDList[index].SpawnItemIDList.IsValidIndex(BoxIndex))
        {
            Log(f"UBoxLootPersonalComponent_as.OnAddItemAS BoxIndex = {BoxIndex} ItemID = {ItemID}  Amount = {Amount} is not have");
            return;
        }

        SpawnWithIDItemIDList[index].SpawnItemIDList[BoxIndex].ItemNum = 0;
        FBoxSpawnItemData RemovedItemData = SpawnWithIDItemIDList[index].SpawnItemIDList[BoxIndex];
         
        Log(f"UBoxLootPersonalComponent_as.OnAddItemAS BoxIndex = {BoxIndex} ItemID = {RemovedItemData.ItemID}  Amount = {RemovedItemData.ItemNum}");
        FBoxContainChangeMessage Message;
        Message.BoxContain = OwnwerBoxContain;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::ItemTag_BoxContain_Change, Message);
    }


    UFUNCTION(BlueprintOverride)
    void SwitchItem_BagToBox(ALyraCharacter GettingPawn, int32 BoxIndex, int32 ItemID, int32 Amount, int32 BagPosIndex, EItemSourceType ItemSourceType)
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        ALyraPlayerState SLPS = GettingPawn.GetLyraPlayerState();
        int64 PlayerUID = SLPS.GetPlayerUID();
        if(!SearchMap.Contains(PlayerUID)) 
        {
            Log(f"UBoxLootPersonalComponent_as.ChangeItem BoxIndex = {BoxIndex} ItemID = {ItemID}  Amount = {Amount} PlayerUID = {PlayerUID} is not have item");
            return;
        }   
        int32 index = SearchMap[PlayerUID];
        if(!SpawnWithIDItemIDList.IsValidIndex(index))
        {
            Log(f"UBoxLootPersonalComponent_as.ChangeItem SpawnWithIDItemIDList has not PlayerUID = {PlayerUID} index = {index}");
            return;
        }

        if(!SpawnWithIDItemIDList[index].SpawnItemIDList.IsValidIndex(BoxIndex))
        {
            Log(f"UBoxLootPersonalComponent_as.ChangeItem BoxIndex = {BoxIndex} ItemID = {ItemID}  Amount = {Amount} is not have");
            return;
        }

        if(!IsValid(GettingPawn)) return;
        UBackpackComponent BackpackComponent = Cast<UBackpackComponent>(GettingPawn.GetBackpackComponent());
        if(!IsValid(BackpackComponent)) return;

        FBoxSpawnItemData ReplacedBoxItem = SpawnWithIDItemIDList[index].SpawnItemIDList[BoxIndex];
        Log(f"ChangeItem UBoxLootPersonalComponent_as==ReplacedBoxItem ItemID:{ReplacedBoxItem.ItemID} ItemNum:{ReplacedBoxItem.ItemNum}");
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
        
        SpawnWithIDItemIDList[index].SpawnItemIDList[BoxIndex].ItemID = ItemID;
        SpawnWithIDItemIDList[index].SpawnItemIDList[BoxIndex].ItemNum = Amount;
        
        if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
            FBoxContainChangeMessage Message;
            Message.BoxContain = OwnwerBoxContain;
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::ItemTag_BoxContain_Change, Message);
            // OnRep_SpawnWithIDItemIDList();
        }
    }

    //获得宝箱容器的道具列表
    UFUNCTION(BlueprintOverride)
    TArray<FBoxSpawnItemData> GetSpawnItemIDList(ALyraCharacter ReceivingPawn)
    { 
        ALyraPlayerState SLPS = ReceivingPawn.GetLyraPlayerState();
        int64 PlayerUID = SLPS.GetPlayerUID();


        if(!SearchMap.Contains(PlayerUID))
        {
            Log(f"UBoxLootPersonalComponent_as.GetSpawnItemIDList SearchMap has not PlayerUID = {PlayerUID}");
            return TArray<FBoxSpawnItemData>();;
        }
        if(!SpawnWithIDItemIDList.IsValidIndex(SearchMap[PlayerUID]))
        {
            Log(f"UBoxLootPersonalComponent_as.GetSpawnItemIDList SpawnWithIDItemIDList has not PlayerUID = {PlayerUID} index = {SearchMap[PlayerUID]}");
            return TArray<FBoxSpawnItemData>();; 
        }         
        
        return SpawnWithIDItemIDList[SearchMap[PlayerUID]].SpawnItemIDList;
    }

    

    UFUNCTION()
    void OnRep_SpawnWithIDItemIDList()
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        int32 size = SpawnWithIDItemIDList.Num();
        bool IsFirst = false;
        for(int32 i = 0; i < size; ++i)
        {
            if(!SearchMap.Contains(SpawnWithIDItemIDList[i].PlayerUID))
            {
                SearchMap.Add(SpawnWithIDItemIDList[i].PlayerUID, i);
                IsFirst = true;
            }
        }

        FBoxContainChangeMessage Message;
        Message.BoxContain = OwnwerBoxContain;
        Message.IsFirst = IsFirst;
        UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::ItemTag_BoxContain_Change, Message);
    }

    UFUNCTION()
    void OnRep_OPenPlayerUIDList(TArray<int64> OldOPenPlayerUIDList)
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        ACharacter LocalPlayer = Gameplay::GetPlayerCharacter(0);
        ALyraCharacter ReceivingCharacter = Cast<ALyraCharacter>(LocalPlayer);
        ALyraPlayerState SLPS = ReceivingCharacter.GetLyraPlayerState();
        int64 PlayerUID = SLPS.GetPlayerUID();
        bool IsInOld = false;
        for(int64 i : OldOPenPlayerUIDList)
        {
            if(i == PlayerUID)
            {
                IsInOld  = true;
            }
        }
        bool IsInNew = false;
        for(int64 i : OPenPlayerUIDList)
        {
            if(i == PlayerUID)
            {
                IsInNew  = true;
            }
        }

        if(IsInOld || !IsInNew)
        {
            return;
        }
        if(IsValid(OwnwerBoxContain.ShowActor))
        {
            OwnwerBoxContain.ShowActor.ShowOpenBox();
            OwnwerBoxContain.ShowActor.ShowEdgeHighLigh(false);
            UGameplayMessageSubsystem::Get().BroadcastMessage(GameplayTags::ItemTag_Box_Open, FOpenBoxMessage(true));
        }
    }

    bool IsOpened(int64 PlayerUID)
    {
        for(int64 i : OPenPlayerUIDList)
        {
            if(PlayerUID != i) continue;
            return true;
        }
        return false;
    }

    UFUNCTION(BlueprintOverride)
    bool IsHasOpen()
    {
        ALyraPlayerController PlayerController = TaskUtil::GetPlayerController();
        if(nullptr == PlayerController) return false;
        ALyraPlayerState PlayerState = PlayerController.GetLyraPlayerState();
        if(nullptr == PlayerController) return false;
        return IsOpened(PlayerState.GetPlayerUID());
    }


    void BoxContainOpenBag(int64 PlayerUID, bool IsFirst)
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        BagUtil::OpenBag();
        UPickContainWndData WndData = Cast<UPickContainWndData>(ViewUtil::GetOrCreateWndData(GameMainWndName::PickContain));
        WndData.BoxContain = OwnwerBoxContain;
        WndData.IsFirst = IsFirst ? IsFirst: OwnwerBoxContain.IsCloseNotOpenover;
        if(!SearchMap.Contains(PlayerUID))
        {
            Log(f"UBoxLootPersonalComponent_as.BoxContainOpenBag SearchMap has not PlayerUID = {PlayerUID}");
            ViewUtil::ShowWnd(GameMainWndName::PickContain); 
            return;
        }
        if(!SpawnWithIDItemIDList.IsValidIndex(SearchMap[PlayerUID]))
        {
            Log(f"UBoxLootPersonalComponent_as.BoxContainOpenBag SpawnWithIDItemIDList has not PlayerUID = {PlayerUID} index = {SearchMap[PlayerUID]}");
            ViewUtil::ShowWnd(GameMainWndName::PickContain); 
            return;
        }
        WndData.SpawnItemIDList = SpawnWithIDItemIDList[SearchMap[PlayerUID]].SpawnItemIDList;
        ViewUtil::ShowWnd(GameMainWndName::PickContain); 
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
        ALyraPlayerState SLPS = Interacter.GetLyraPlayerState();
        if(nullptr == SLPS)
        {
        return CurInteractAbilityID;
        }
        int64 PlayerUID = SLPS.GetPlayerUID();               
        if(IsOpened(PlayerUID))
        {
            CurInteractAbilityID = OwnwerBoxContain.GetInteractAbilityID();
        }

        return CurInteractAbilityID;
    }

    //第一次随机生成个人宝箱内容
    void SetRandomSpawnItemIDList(int64 PlayerUID)
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        if(SearchMap.Contains(PlayerUID)) return;
       
        FBoxContainData BoxContainData = FBoxContainData();
        bool HasGet = Neon::GetFBoxContainDataByID( OwnwerBoxContain.GetID(), BoxContainData);
        if(!HasGet) return;

        FName SpawnGroupName = BoxContainData.SpawnGroupName;
        auto _World = FAngelscriptGameThreadScopeWorldContext(GetWorld());
        UItemTableMgr TableMgr = UItemTableMgr::Get();
        if(!IsValid(TableMgr)) return;

        int32 DifficultyLevel = int32(Neon::GetGameDifficultyLevel());
        FName SpawnRowName = FName(FString::Format("{0}_Difficulty{1}", SpawnGroupName.ToString(),DifficultyLevel));
        FBoxContainSpawnItemsConfig SpawnItemsData;
        bool bHas = TableMgr.GetBoxContainSpawnItemsCfgByKey(SpawnRowName, SpawnItemsData);

        if(!bHas) return;
        if(SpawnItemsData.SpawnGroupRuleID > 0)
        {
            RandomItemIDListBySpawnGroupRuleID(PlayerUID, SpawnItemsData.SpawnGroupRuleID);
            return;
        }

        int32 ItemNumRandom = Math::RandRange(SpawnItemsData.RandomNumMin, SpawnItemsData.RandomNumMax);
       
        TArray<int32> weightMap;
        int32 size = SpawnItemsData.ItemIDToWeightList.Num();
        int32 total_weight = 0;
        for(int32 i = 0; i  < size ; ++i)
        {
           weightMap.Add(SpawnItemsData.ItemIDToWeightList[i].Weight);
           total_weight += SpawnItemsData.ItemIDToWeightList[i].Weight;
        }

        /*
        int32 Num = ItemNumRandom;
        if(Num > size)
        {   
            for(int32 i = 0; i <size; ++i)
            {
                FBoxSpawnItemData temp;
                temp.ItemID = SpawnItemsData.ItemIDToWeightList[i].ItemID;
                temp.ItemNum = SpawnItemsData.ItemIDToWeightList[i].ItemNum;
                SpawnItemIDList.Add(temp);
            }
            return;
        }
        */

        FBoxSpawnWithIDItemDatas SpawnWithIDItemDatas;
        //1.生成宝箱掉落数据
        for(int32 i = 0; i <SpawnItemsData.ItemIDToProbList.Num(); ++i)
        {
            int32 RandomProb = Math::RandRange(0, 100);
            if(SpawnItemsData.ItemIDToProbList[i].Prob < RandomProb) continue;
            FBoxSpawnItemData temp;
            temp.ItemID = SpawnItemsData.ItemIDToProbList[i].ItemID;
            temp.ItemNum = SpawnItemsData.ItemIDToProbList[i].ItemNum;
            SpawnWithIDItemDatas.SpawnItemIDList.Add(temp);
        }

        for(int32 i = 0; i <ItemNumRandom; ++i)
        {
            //int32 index = SelectSingleByWeight(weightMap);
            int32 index = SelectSingleByWeightRepeat(total_weight, weightMap);
            if(index < 0) continue;
            FBoxSpawnItemData temp;
            temp.ItemID = SpawnItemsData.ItemIDToWeightList[index].ItemID;
            temp.ItemNum = SpawnItemsData.ItemIDToWeightList[index].ItemNum;
            SpawnWithIDItemDatas.SpawnItemIDList.Add(temp);
        }
        //2.玩家归属
        SpawnWithIDItemDatas.PlayerUID = PlayerUID;
        int32 index = SpawnWithIDItemIDList.Num();
        SearchMap.Add(PlayerUID, index);
        SpawnWithIDItemIDList.Add(SpawnWithIDItemDatas);
    }

    
    int32 SelectSingleByWeightRepeat(int32 total_weight,  TArray<int32> &weightMap)
    {
        int32 Randomweight = Math::RandRange(0, total_weight);
        for(int32 i = 0; i <weightMap.Num(); ++i)
        {         
            if(Randomweight <= weightMap[i])
            {
                return i;
            }
            Randomweight -= weightMap[i];
        }       
        return -1;
    }

    int32 SelectSingleByWeight( TArray<int32> &weightMap)
    {
        int32 total_weight  = 0;
        for(int32 i = 0; i <weightMap.Num(); ++i)
        {
            total_weight += weightMap[i];
        }
        int32 Randomweight = Math::RandRange(0, total_weight);
        for(int32 i = 0; i <weightMap.Num(); ++i)
        {         
            if(Randomweight <= weightMap[i])
            {
                weightMap.RemoveAt(i);
                return i;
            }
            Randomweight -= weightMap[i];
        }       
        return -1;
    }
    
    void RandomItemIDListBySpawnGroupRuleID(int64 PlayerUID, int32 GroupRuleID)
    {

        UItemTableMgr ItemTableMgr = UItemTableMgr::Get();
        if (!IsValid(ItemTableMgr))
        {
            Log("UBoxLootPersonalComponent_as::RandomItemIDListBySpawnGroupRuleID: ItemTableMgr is Invalid !!");
            return;
        }

        TMap<int32, int32> RandomSpawnItemMap;
        ItemTableMgr.SpawnItemIDByBoxGroupRuleID(GroupRuleID, RandomSpawnItemMap);

        FBoxSpawnWithIDItemDatas SpawnWithIDItemDatas;
        for(auto & i : RandomSpawnItemMap)
        {
            FBoxSpawnItemData temp;
            temp.ItemID = i.GetKey();
            temp.ItemNum = i.GetValue();
            SpawnWithIDItemDatas.SpawnItemIDList.Add(temp);
        }
        SpawnWithIDItemDatas.PlayerUID = PlayerUID;
        SpawnWithIDItemDatas.SpawnItemIDList.Shuffle();
        int32 index = SpawnWithIDItemIDList.Num();
        SearchMap.Add(PlayerUID, index);
        SpawnWithIDItemIDList.Add(SpawnWithIDItemDatas);
    }
};