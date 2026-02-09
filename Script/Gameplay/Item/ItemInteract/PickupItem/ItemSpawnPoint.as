class AItemSpawnPoint_as : AActor
{   
    // 刷新规则组名
    UPROPERTY(Category = "config", meta = (Tooltip = "参考表:/Game/Gameplay/DataTable/Item/DT_SpawnItemCfg"))
	FName SpawnGroupName = FName("");

    // 动态给与的行为ID
    UPROPERTY(Category = "config",  DisplayName = "ActionID",  meta = (Tooltip = "参考表:/Game/Gameplay/Item/Action/ID_InteractAction'"))
	int32 ActionID = -1;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        if(!HasAuthority()) return;
        SpawnItemInteractByWeight();
    }   
    

    void SpawnItemInteractByWeight()
    {
        auto _World = FAngelscriptGameThreadScopeWorldContext(GetWorld());
        UItemTableMgr TableMgr = UItemTableMgr::Get();
        if(!IsValid(TableMgr)) return;

        FSpawnItemConfig SpawnItemData;
        int32 DifficultyLevel = int32(Neon::GetGameDifficultyLevel());
        FName SpawnRowName = FName(FString::Format("{0}_Difficulty{1}", SpawnGroupName.ToString(),DifficultyLevel));
        bool bHas = TableMgr.GetSpawnItemCfgByKey(SpawnRowName, SpawnItemData);
        if(!bHas)
        {
            Log(f"AItemSpawnPoint_as.SpawnItemInteractByWeight FSpawnItemConfig Invalid !! SpawnGroupName = {SpawnGroupName}");
            return;
        }
        int32 ItemID = GetInteractItemIDByWeight(SpawnItemData);

        if(ItemID <= 0)
        {
            return;           
        }
        ANeonItemInteract ItemInteract = Neon::CreateItemInteractByID(this, ItemID, GetActorTransform());
        if(ActionID > 0)
        {
            ItemInteract.SetDynamicInteractActionID(ActionID);
        }
        
    }

    int32 GetInteractItemIDByWeight( FSpawnItemConfig &SpawnItemData)
    {
        int32 total_weight  = 0;
        for(TMapIterator<int32,int32> i : SpawnItemData.ItemIDToWeightMap)
        {
            total_weight += i.GetValue();
        }
        int32 Random = Math::RandRange(0, total_weight);
        for(TMapIterator<int32,int32> i : SpawnItemData.ItemIDToWeightMap)
        {
            if(Random <= i.GetValue())
            {
                return i.GetKey();
            }
            Random -= i.GetValue();
        }

        Log(f"AItemSpawnPoint_as.GetInteractItemIDByWeight cant find itemid by Weight !! SpawnGroupName = {SpawnGroupName}");
        return -1;
    }

};