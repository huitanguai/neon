UCLASS()
class UBoxLootCommonComponent_as : UBoxLootComponent_as
{
    //生成的道具ID列表
    UPROPERTY(NotVisible, Replicated, ReplicatedUsing = OnRep_SpawnItemIDList)
    TArray<FBoxSpawnItemData> SpawnItemIDList;

    // 是否打开中
    UPROPERTY(NotVisible, Replicated)
    bool bOpening = false;

    UPROPERTY(NotVisible, Replicated)
    int64 OpeningPlayerUID = -1;

    //是否打开过
    UPROPERTY(NotVisible, Replicated, ReplicatedUsing = OnRep_bHasOpen)
    bool bHasOpen = false;


    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        SetIsReplicated(true);
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        if (GetWorld().GetNetMode() != ENetMode::NM_Client)
        {
            if(OwnwerBoxContain.ActivationID < 0)
            {
                OwnwerBoxContain.bCanOpen = true;
                System::SetTimerByName(this, n"RandomSpawnItems", 3.f, false);
            }
            else
            {
                OwnwerBoxContain.bCanOpen = false;
                OwnwerBoxContain.CreateTaskItemActorComponent();
            }
        }
    }

    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason EndPlayReason)
    {
        SpawnItemIDList.Empty();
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


    UFUNCTION()
    void OnRep_SpawnItemIDList()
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

    UFUNCTION(BlueprintOverride)
    bool IsHasOpen()
    {
        return bHasOpen;
    }

    //交互后
    UFUNCTION(BlueprintOverride)
    void OnInteractInputAS(ALyraCharacter Interacter)
    {
        // if(IsValid(ShowActor))
        // {
        //     ShowActor.ShowOpenBox();
        // }
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        if(nullptr == Interacter)
        {
            return;
        }
        ALyraPlayerState InteracterPlayerState= Interacter.GetLyraPlayerState();
        if(nullptr == InteracterPlayerState)
        {
            return;
        }
        int64 InteracterPlayeUD = InteracterPlayerState.GetPlayerUID();
        if(bOpening)
        {
            if(InteracterPlayeUD ==  OpeningPlayerUID )
            {
                return;
            }
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("CantInteract"));
            return;
        }

        if(OpeningPlayerUID > 0 && InteracterPlayeUD != OpeningPlayerUID)
        {
            ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("CantInteract"));
            return;
        }

        const UNeonItemGlobalGameSetting ItemGlobalGameSetting = UNeonItemGlobalGameSetting.GetDefaultObject();
        if(nullptr == ItemGlobalGameSetting)
        {
            Log(f"UBoxLootCommonComponent_as::OnInteractInputAS ItemGlobalGameSetting Is Null!!!!");
            return;
        }
        int32 CurInteractAbilityID = GetCurInteractAbilityID(Interacter);
        Neon::TryActiveInteract(Interacter, ItemGlobalGameSetting.TriggerTag_Interact_Base, EInteractType::BoxContain, OwnwerBoxContain.GetID(), OwnwerBoxContain.GetInstanceIndex(), CurInteractAbilityID);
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
    
    UFUNCTION(BlueprintOverride)
    bool OpenBox(APawn ReceivingPawn)
    {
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
        if(!SpawnItemIDList.IsValidIndex(BoxIndex))
        {
            Log(f"UBoxLootCommonComponent_as.ResponseAddItemAS BoxIndex = {BoxIndex} ItemID = {ItemID}  Amount = {Amount} is not have");
            return;
        }   
        if(SpawnItemIDList[BoxIndex].ItemNum <= 0)
        {
            Log(f"UBoxLootCommonComponent_as.ResponseAddItemAS BoxIndex = {BoxIndex} ItemID = {ItemID}  Amount = {Amount} ItemNum is 0");
            return;
        }
        SpawnItemIDList[BoxIndex].ItemNum = 0;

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
             OnRep_SpawnItemIDList();
        }
    }

    UFUNCTION(BlueprintOverride)
    void SwitchItem_BagToBox(ALyraCharacter GettingPawn, int32 BoxIndex, int32 ItemID, int32 Amount, int32 BagPosIndex, EItemSourceType ItemSourceType)
    {
        if(GetWorld().GetNetMode() == ENetMode::NM_DedicatedServer)
        {
            Log("ChangeItem UBoxLootCommonComponent_as==IsDs");
        }
        else if(GetWorld().GetNetMode() == ENetMode::NM_Client)
        {
            Log("ChangeItem UBoxLootCommonComponent_as==IsClient");
        }

        if(SpawnItemIDList.IsEmpty()) return;
        if(!SpawnItemIDList.IsValidIndex(BoxIndex)) return;
        
        if(!IsValid(GettingPawn)) return;
        UBackpackComponent BackpackComponent = Cast<UBackpackComponent>(GettingPawn.GetBackpackComponent());
        if(!IsValid(BackpackComponent)) return;
        
        //即将被替换的宝箱格子数据
        FBoxSpawnItemData ReplacedBoxItem = SpawnItemIDList[BoxIndex];
        Log(f"ChangeItem UBoxLootCommonComponent_as==ReplacedBoxItem ItemID:{ReplacedBoxItem.ItemID} ItemNum:{ReplacedBoxItem.ItemNum}");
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
        
        SpawnItemIDList[BoxIndex].ItemID = ItemID;
        SpawnItemIDList[BoxIndex].ItemNum = Amount;
        
        if(GetWorld().GetNetMode() != ENetMode::NM_DedicatedServer)
        {
             OnRep_SpawnItemIDList();
        }
    }

    //获得宝箱容器的道具列表
    UFUNCTION(BlueprintOverride)
    TArray<FBoxSpawnItemData> GetSpawnItemIDList(ALyraCharacter ReceivingPawn)
    {
         return SpawnItemIDList;
    }
    
    void SetbOpening(bool Value)
    {
        bOpening = Value;
    }
    
    void SetOpeningPlayerUID(int64 Value)
    {
        OpeningPlayerUID = Value;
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
        WndData.SpawnItemIDList = SpawnItemIDList;
        WndData.BoxContain = OwnwerBoxContain;
        WndData.IsFirst = IsFirst ? IsFirst : OwnwerBoxContain.IsCloseNotOpenover;
        ViewUtil::ShowWnd(GameMainWndName::PickContain);
    }

    UFUNCTION()
    void RandomSpawnItems()
    {
        OnRandomSpawnItemIDList();
    }

    //UFUNCTION(BlueprintOverride)
    void OnRandomSpawnItemIDList()
    {
        ANeonBoxContain_as OwnwerBoxContain = GetOwnerBoxContain();
        if(nullptr == OwnwerBoxContain)
        {
            return;
        }
        SpawnItemIDList.Empty();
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
            RandomItemIDListBySpawnGroupRuleID( SpawnItemsData.SpawnGroupRuleID);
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

        for(int32 i = 0; i <SpawnItemsData.ItemIDToProbList.Num(); ++i)
        {
            int32 RandomProb = Math::RandRange(0, 100);
            if(SpawnItemsData.ItemIDToProbList[i].Prob < RandomProb) continue;
            FBoxSpawnItemData temp;
            temp.ItemID = SpawnItemsData.ItemIDToProbList[i].ItemID;
            temp.ItemNum = SpawnItemsData.ItemIDToProbList[i].ItemNum;
            SpawnItemIDList.Add(temp);
        }

        for(int32 i = 0; i <ItemNumRandom; ++i)
        {
            //int32 index = SelectSingleByWeight(weightMap);
            int32 index = SelectSingleByWeightRepeat(total_weight, weightMap);
            if(index < 0) continue;
            FBoxSpawnItemData temp;
            temp.ItemID = SpawnItemsData.ItemIDToWeightList[index].ItemID;
            temp.ItemNum = SpawnItemsData.ItemIDToWeightList[index].ItemNum;
            SpawnItemIDList.Add(temp);
        }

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


    void RandomItemIDListBySpawnGroupRuleID(int32 GroupRuleID)
    {

        UItemTableMgr ItemTableMgr = UItemTableMgr::Get();
        if (!IsValid(ItemTableMgr))
        {
            Log("UBoxLootCommonComponent_as::RandomItemIDListBySpawnGroupRuleID: ItemTableMgr is Invalid !!");
            return;
        }

        TMap<int32, int32> RandomSpawnItemMap;
        FCheckItemGroupRandomGen CanInRandompooldelegate;
        CanInRandompooldelegate.BindUFunction(this, n"CanInRandompool");
        ItemTableMgr.SpawnItemIDByBoxGroupRuleID(GroupRuleID, RandomSpawnItemMap, CanInRandompooldelegate);
        for(auto & i : RandomSpawnItemMap)
        {
            FBoxSpawnItemData temp;
            temp.ItemID = i.GetKey();
            temp.ItemNum = i.GetValue();
            SpawnItemIDList.Add(temp);
        }
        SpawnItemIDList.Shuffle();
    }

    UFUNCTION()
    bool CanInRandompool(int32 value)
    {
        //Log(n"TaskTest", f"检查物品：{value}");
        //读钥匙刷新表
        UObject TempTableObject = LoadObject(this, "/Game/Gameplay/CfgTableExportData/DT_KeyRefreshRule.DT_KeyRefreshRule");
        if(TempTableObject != nullptr)
        {
            UDataTable DataTable = Cast<UDataTable>(TempTableObject);
            FTableCfg_KeyRefreshRule KeyFreshRule;
            if(DataTable.FindRow(FName(String::Conv_IntToString(value)), KeyFreshRule))
            {
                //任务ID为0不刷
                if(KeyFreshRule.TaskID == 0)
                {
                    return false;
                }

                //判断钥匙是否和本局游戏的任务匹配
                UTaskDataProvider TaskDataProvider = UTaskDataProvider::Get();
                if(IsValid(TaskDataProvider))
                {
                    for(auto & TempTaskPair : TaskDataProvider.TaskList)
                    {
                        if(TempTaskPair.GetValue().TaskId == KeyFreshRule.TaskID)
                        {
                            //Log(n"TaskTest", f"钥匙ID：{KeyFreshRule.ItemID}  匹配了任务ID：{KeyFreshRule.TaskID}");
                            return true;
                        }
                    }
                }
                return false;
            }
        }
        return true;
    }

};