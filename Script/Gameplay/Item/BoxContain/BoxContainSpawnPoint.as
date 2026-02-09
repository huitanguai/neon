class ABoxContainSpawnPoint_as : AActor
{   
    // 刷新规则组名
    UPROPERTY(Category = "config", meta = (Tooltip = "参考表:/Game/Gameplay/DataTable/Item/DT_SpawnBoxContainCfg"))
	FName SpawnGroupName = FName("");

    // 激活容器的ID
    UPROPERTY(Category = "config",  DisplayName = "ActorId")
	int32 ActivationID = -1;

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


        FSpawnBoxContainConfig SpawnBoxData;
        bool bHas = TableMgr.GetSpawnBoxContainItemCfgByKey(SpawnGroupName, SpawnBoxData);
        if(!bHas)
        {
            Log(f"ABoxContainSpawnPoint_as.SpawnItemInteractByWeight FSpawnBoxContainConfig Invalid !! SpawnGroupName = {SpawnGroupName}");
            return;
        }

        int32 ItemID = GetInteractItemIDByWeight(SpawnBoxData);
        if(ItemID <= 0)
        {
            return;           
        }
        
        ANeonBoxContain BoxContain = Neon::CreateBoxContainByID(this, ItemID, GetActorTransform());
        ANeonBoxContain_as BoxContainAs = Cast<ANeonBoxContain_as>(BoxContain);
        if(IsValid(BoxContainAs))
        {
            BoxContainAs.SetActivationID(ActivationID);
        }
    }

    int32 GetInteractItemIDByWeight( FSpawnBoxContainConfig &SpawnBoxData)
    {
        int32 total_weight  = 0;
        for(TMapIterator<int32,int32> i : SpawnBoxData.ItemIDToWeightMap)
        {
            total_weight += i.GetValue();
        }
        int32 Random = Math::RandRange(0, total_weight);
        for(TMapIterator<int32,int32> i : SpawnBoxData.ItemIDToWeightMap)
        {
            if(Random <= i.GetValue())
            {
                return i.GetKey();
            }
            Random -= i.GetValue();
        }

        Log(f"ABoxContainSpawnPoint_as.GetInteractItemIDByWeight cant find itemid by Weight !! SpawnGroupName = {SpawnGroupName}");
        return -1;
    }

};