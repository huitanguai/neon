struct FItemIDArray
{
    TArray<int32> Items;
}

delegate bool FCheckItemGroupRandomGen(int32 Item);

class UItemTableMgr:UScriptWorldSubsystem
{

    FName UniqueRowKey = FName("UniqueRowName");

    TMap<FName,FString> TableKeyMap;
    TMap<FName,UDataTable> TableConfig;

    TMap<int32, FItemIDArray> ItemGroupMap;

    UFUNCTION(BlueprintOverride)
    void Initialize()
    {
        Log("ItemTableMgr Initialized!");
        InitTbaleConfig();
        SetItemGroupCached();
    }   

    UFUNCTION()
    void InitTbaleConfig()
    {
        TableKeyMap.Add(FName("SpawnItemConfig"),"/Game/Gameplay/DataTable/Item/DT_SpawnItemCfg.DT_SpawnItemCfg");
        TableKeyMap.Add(FName("SpawnBoxContainConfig"),"/Game/Gameplay/DataTable/Item/DT_SpawnBoxContainCfg.DT_SpawnBoxContainCfg");
        TableKeyMap.Add(FName("BoxContainSpawnItemsConfig"),"/Game/Gameplay/DataTable/Item/DT_BoxContainSpawnItemsConfig.DT_BoxContainSpawnItemsConfig");
        TableKeyMap.Add(FName("MonsterItemDropConfig"),"/Game/Gameplay/DataTable/Item/DT_MonsterItemDropCfg.DT_MonsterItemDropCfg");
        TableKeyMap.Add(FName("PlayerDeathDropConfig"),"/Game/Gameplay/DataTable/Item/DT_PlayerDeathDropCfg.DT_PlayerDeathDropCfg");
        TableKeyMap.Add(FName("ItemQualityLoadingConfig"),"/Game/Gameplay/DataTable/Item/DT_ItemQualityLoadingConfig");
        TableKeyMap.Add(FName("ItemConfig"),"/Game/Gameplay/CfgTableExportData/DT_Item.DT_Item");
    }

    
    UFUNCTION()
    UDataTable GetCfgData(FName TableName)
    {
        UDataTable TDataTable;
        TableConfig.Find(TableName,TDataTable);
        if(TDataTable == nullptr)
        {
            FString TablePath;
            TableKeyMap.Find(TableName,TablePath);
            if(!TablePath.IsEmpty())
            {
                UObject TempTableObject = LoadObject(this, TablePath);
                if(TempTableObject != nullptr)
                {
                    TDataTable = Cast<UDataTable>(TempTableObject);
                    TableConfig.Add(TableName,TDataTable);
                }
            }
        }
        return TDataTable;
    }

    

    UFUNCTION()
    bool GetSpawnItemCfgByKey(FName GroupName,FSpawnItemConfig& OutData)
    {
        UDataTable TDataTable = GetCfgData(n"SpawnItemConfig");
        if(TDataTable == nullptr)
        {
            Log(f"UItemTableMgr.GetSpawnItemCfgByKey FSpawnItemConfig Invalid !! GroupName = {GroupName}");
            return false;
        }
        return TDataTable.FindRow(GroupName, OutData);
    }

    UFUNCTION()
    bool GetSpawnBoxContainItemCfgByKey(FName GroupName,FSpawnBoxContainConfig& OutData)
    {
        UDataTable TDataTable = GetCfgData(n"SpawnBoxContainConfig");
        if(TDataTable == nullptr) 
        {
            Log(f"UItemTableMgr.GetSpawnBoxContainItemCfgByKey FSpawnBoxContainConfig Invalid !! GroupName = {GroupName}");
            return false;
        }
        return TDataTable.FindRow(GroupName, OutData);
    }

    UFUNCTION()
    bool GetBoxContainSpawnItemsCfgByKey(FName GroupName,FBoxContainSpawnItemsConfig& OutData)
    {
        UDataTable TDataTable = GetCfgData(n"BoxContainSpawnItemsConfig");
        if(TDataTable == nullptr) 
        {
            Log(f"UItemTableMgr.GetBoxContainSpawnItemsCfgByKey FSpawnItemConfig Invalid !! GroupName = {GroupName}");
            return false;
        }
        return TDataTable.FindRow(GroupName, OutData);
    }

    UFUNCTION()
    bool GetMonsterItemDropItemsCfgByKey(FName GroupName,FMonsterItemDropConfig& OutData)
    {
        UDataTable TDataTable = GetCfgData(n"MonsterItemDropConfig");
        if(TDataTable == nullptr) 
        {
            Log(f"UItemTableMgr.GetMonsterItemDropItemsCfgByKey FMonsterItemDropConfig Invalid !! GroupName = {GroupName}");
            return false;
        }
        return TDataTable.FindRow(GroupName, OutData);
    }

    UFUNCTION()
    bool GetPlayerDeathDropCfg(FPlayerDeathDropConfig& OutData)
    {
        UDataTable TDataTable = GetCfgData(n"PlayerDeathDropConfig");
        if(TDataTable == nullptr) 
        {
            Log(f"UItemTableMgr.GetPlayerDeathDropCfg FPlayerDeathDropConfig Invalid !! RowName = UniqueRowName");
            return false;
        }
        return TDataTable.FindRow(UniqueRowKey, OutData);
    }

    UFUNCTION()
    bool GetItemQualityLoadingCfg(FItemQualityLoadingConfig& OutData)
    {
        UDataTable TDataTable = GetCfgData(n"ItemQualityLoadingConfig");
        if(TDataTable == nullptr) 
        {
            Log(f"UItemTableMgr.GetItemQualityLoadingCfg FItemQualityLoadingConfig Invalid !! RowName = UniqueRowName");
            return false;
        }
        return TDataTable.FindRow(UniqueRowKey, OutData);
    }


    void SetItemGroupCached()
    {
        UDataTable TDataTable;
        TableConfig.Find(n"ItemConfig",TDataTable);
        if(TDataTable == nullptr)
        {
            FString TablePath;
            TableKeyMap.Find(n"ItemConfig",TablePath);
            if(!TablePath.IsEmpty())
            {
                UObject TempTableObject = LoadObject(this, TablePath);
                if(TempTableObject != nullptr)
                {
                    TDataTable = Cast<UDataTable>(TempTableObject);
                    TableConfig.Add(n"ItemConfig",TDataTable);
                }
                else
                {
                    Log(f"UItemTableMgr.SetItemDropGroupCached ItemConfig Invalid !!");
                }
            }
        }
        TArray<FTableCfg_Item> List = TArray<FTableCfg_Item>();
        TDataTable.GetAllRows(List);
        for(auto & i : List)
        {
            for(auto j : i.ItemGroupID)
            {
                if(!ItemGroupMap.Contains(j))
                {
                    FItemIDArray temp;
                    temp.Items.AddUnique(i.ID);
                    ItemGroupMap.Add(j, temp);
                }
                ItemGroupMap[j].Items.AddUnique(i.ID);
            }
        }
    }

    TArray<int32> GetItemGroupByID(int32 ItemGroupID)
    {
        if(!ItemGroupMap.Contains(ItemGroupID))
        {
            return TArray<int32>();
        }
        return ItemGroupMap[ItemGroupID].Items;
    }

    void SpawnItemIDByBoxGroupRuleID(int32 GroupRuleID, TMap<int32, int32> & ItemIDMap, 
    FCheckItemGroupRandomGen CanInRandompooldelegate = FCheckItemGroupRandomGen()/*, 
    FCheckItemGroupRandomGen CanPostRandomGetdelegate = FCheckItemGroupRandomGen()*/)
    {
        FBoxDropRuleConfig BoxDropRuleData = FBoxDropRuleConfig();
        bool HasGet1 = Neon::GetFBoxDropRuleConfigByID( GroupRuleID, BoxDropRuleData);
        if(!HasGet1) return;

        int32 size = BoxDropRuleData.DropGroupInfos.Num();
        int32 total_weight = 0;
        for(int32 i = 0; i  < size ; ++i)
        {
           total_weight += BoxDropRuleData.DropGroupInfos[i].Weight;
        }
        int32 RandomWeight = Math::RandRange(0, total_weight);
        int32 SelectDropGroupID = 0;
        for(int32 i = 0; i  < size ; ++i)
        {
            if(RandomWeight <= BoxDropRuleData.DropGroupInfos[i].Weight)
            {
                SelectDropGroupID = BoxDropRuleData.DropGroupInfos[i].DropGroupID;
                break;
            }
            RandomWeight -= BoxDropRuleData.DropGroupInfos[i].Weight;
        }
        //Print("xuyongqi SpawnItemIDByBoxGroupRuleID GroupRuleID: "+GroupRuleID+"  total_weight "+total_weight+"  SelectDropGroupID "+SelectDropGroupID);
        FDropGroupConfig DropGroupData = FDropGroupConfig();
        bool HasGet2 = Neon::GetFDropGroupConfigByID( SelectDropGroupID, DropGroupData);
        if(!HasGet2) return;
        for(auto & i: DropGroupData.ItemGroupInfos)
        {
            for(auto & j : i.Items)
            {
                float RandomProb2 = Math::RandRange(0.f, 100.f);
                if(RandomProb2 > j.Prob) continue;
                int32 RandomNum = Math::RandRange(j.RandomNumMin, j.RandomNumMax);
                RandomSelectItemFormItemGroup(RandomNum,j.ItemGroupID, ItemIDMap, CanInRandompooldelegate/*, CanPostRandomGetdelegate*/);
            }
        }
    }

    void RandomSelectItemFormItemGroup(int32 Num, int32 ItemGroupID, TMap<int32, int32> & ItemIDMap, FCheckItemGroupRandomGen CanInRandompooldelegate/*, FCheckItemGroupRandomGen CanPostRandomGetdelegate*/)
    {
        TArray<int32> Temp = GetItemGroupByID(ItemGroupID);
        if(CanInRandompooldelegate.IsBound())
        {
            for(int32 i = Temp.Num() -1; i >= 0; --i)
            {
                if(!CanInRandompooldelegate.Execute(Temp[i]))
                {
                    Temp.RemoveAt(i);
                }
            }
        }
        Temp.Shuffle();
        if(Num > Temp.Num())
        {
            Log(f"UItemTableMgr.RandomSelectItemFormItemGroup has Spawn null Item !!!");
        }
        else
        {
            Temp.SetNum(Num);
        }
        
        for(int32 itemID : Temp)
        {
            /*
            if(CanPostRandomGetdelegate.IsBound() && !CanPostRandomGetdelegate.Execute(itemID))
            {
                continue;
            }
            */
            if(!ItemIDMap.Contains(itemID))
            {
                ItemIDMap.Add(itemID, 1);
            }
            else
            {
                ItemIDMap[itemID] += 1;
            }
        }
    }
};