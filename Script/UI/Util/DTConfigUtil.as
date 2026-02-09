namespace DTConfigUtil
{
    const FName ShopItemTableName = n"ShopItem";
    const FName ItemTableName = n"Item";
    const FName ItemContainerName = n"ItemContainer";
    const FName CommonMoneyRowName = n"8001";
    const FName WeaponAdditionalDataTableName = n"WeaponAdditionalData";
    const FName UltimateSkillTableName = n"UltimateSkillData";
    const FName NormalSkillTableName = n"NormalSkillData";
    const FName ColorCfgTableName = n"ColorCfg";
    const FName LevelCfgTableName = n"LevelCfg";
    const FName GrenadeTableName = n"Grenade";
    const FName WeaponPageTabTableName = n"WeaponPageTab";
    const FName HudTipLocationName = n"HudTipLocation";
    const FName WeaponTableName = n"Weapon";
    const FName HeroConfigTableName = n"HeroConfig";
    const FName BasicSetupTableName = n"BasicSetup";
    const FName BoxContainTypeIDConfigName = n"BoxContainTypeIDConfig";
    const FName ItemTypeCategoryDataTableName = n"ItemTypeCategoryData";
    const FName SystemConfigDataTableName = n"SystemConfigData";
    const FName ItemComposeTableName = n"ItemCompose";
    const FName ItemDecomposeTableName = n"ItemDecompose";
    const FName MapDataTableName = n"GameModeMap";


    const int32 CommonMoneyItemCfgID = 8001;

    //@param [DataAliasName] DT表在DT_AllData中的别名
    TArray<FName> GetAllRowNames(FName DataAliasName)
    {
        auto AllNames = UDTAccessSystem::Get().GetAllRowNames(DataAliasName);
        return AllNames;
    }
    
    FTableCfg_Item GetItemCfg(const FName& ItemStrID)
    {
        FTableCfg_Item ItemCfg;
        UDTAccessSystem::Get().FindRow(ItemTableName, ItemStrID, ItemCfg);

        return ItemCfg;
    }

    FTableCfg_Item GetItemCfgByID(int32 ItemCfgID)
    {
        FName ItemStrID(String::Conv_IntToString(ItemCfgID));
        return GetItemCfg(ItemStrID);
    }


    FTableCfg_ShopItem GetShopItemCfgByGoodsID(int32 InGoodID)
    {
        FTableCfg_ShopItem ShopCfg;
        FName ItemStrID = FName(String::Conv_IntToString(InGoodID));
        UDTAccessSystem::Get().FindRow(ShopItemTableName, ItemStrID, ShopCfg);
        return ShopCfg;
    }

    FNeonWeaponAdditionalData GetWeaponAdditionalDataByID(int32 WeaponID)
    {
        FNeonWeaponAdditionalData WeaponAdditionalData;
        UDTAccessSystem::Get().FindRow(WeaponAdditionalDataTableName, FName(String::Conv_IntToString(WeaponID)), WeaponAdditionalData);
        return WeaponAdditionalData;
    }

    FTableCfg_ItemContainer GetItemContainerCfg(const FName& ItemContainerStrID)
    {
        FTableCfg_ItemContainer ItemContainerCfg;
        UDTAccessSystem::Get().FindRow(ItemContainerName, ItemContainerStrID, ItemContainerCfg);

        return ItemContainerCfg;
    }

    FTableCfg_ItemContainer GetItemContainerCfgByID(int32 ItemCfgID)
    {
        FName ItemStrID(String::Conv_IntToString(ItemCfgID));
        return GetItemContainerCfg(ItemStrID);
    }

    FTableCfg_ItemCompose GetItemComposeCfgByID(int32 ItemComposeCfgID)
    {
        FName ItemComposeStrID(String::Conv_IntToString(ItemComposeCfgID));
        FTableCfg_ItemCompose ItemComposeCfg;
        UDTAccessSystem::Get().FindRow(ItemComposeTableName, ItemComposeStrID, ItemComposeCfg);
        return ItemComposeCfg;
    }

    FTableCfg_ItemDecompose GetItemDecomposeCfgByID(int32 ItemDecomposeCfgID)
    {
        FName ItemDecomposeStrID(String::Conv_IntToString(ItemDecomposeCfgID));
         FTableCfg_ItemDecompose ItemDecomposeCfg;
        UDTAccessSystem::Get().FindRow(ItemDecomposeTableName, ItemDecomposeStrID, ItemDecomposeCfg);
        return ItemDecomposeCfg;
    }

    TArray<FTableCfg_ItemCompose> GetAllItemComposeCfg()
    {
        TArray<FTableCfg_ItemCompose> Result;
        TArray<FName> AllRowNames = GetAllRowNames(ItemComposeTableName);
        for (auto RowName : AllRowNames)
        {
            FTableCfg_ItemCompose Cfg;
            UDTAccessSystem::Get().FindRow(ItemComposeTableName, RowName, Cfg);
            Result.Add(Cfg);
        }
        return Result;
    }

    // 根据合成结果 ItemID 获取 ItemCompose 表中对应行（ItemID 为合成结果的那一行）
    FTableCfg_ItemCompose GetItemComposeCfgByResultItemID(int32 ResultItemID)
    {
        FTableCfg_ItemCompose EmptyCfg;
        if (ResultItemID <= 0)
        {
            return EmptyCfg;
        }
        TArray<FTableCfg_ItemCompose> AllCompose = GetAllItemComposeCfg();
        for (auto Cfg : AllCompose)
        {
            if (Cfg.ItemID == ResultItemID)
            {
                return Cfg;
            }
        }
        return EmptyCfg;
    }

    // 根据合成结果 ItemID 获取 ItemCompose 表中对应行的材料列表（ItemComposeParts 对应的 ItemID+数量）
    // 若表结构字段名不同（如 Parts、RequiredItems 等），需在引擎中确认 FTableCfg_ItemCompose 的实际成员名后调整
    TArray<FItemPartsInfo> GetItemComposePartsList(int32 ResultItemID)
    {
        TArray<FItemPartsInfo> Result;
        if (ResultItemID <= 0)
        {
            return Result;
        }
        TArray<FTableCfg_ItemCompose> AllCompose = GetAllItemComposeCfg();
        for (auto Cfg : AllCompose)
        {
            
            if (Cfg.ItemID != ResultItemID)
            {
                continue;
            }
            Result = Cfg.ItemComposeParts;
            break;
        }
        return Result;
    }

    TArray<FTableCfg_ItemDecompose> GetAllItemDecomposeCfg()
    {
        TArray<FTableCfg_ItemDecompose> Result;
        TArray<FName> AllRowNames = GetAllRowNames(ItemDecomposeTableName);
        for (auto RowName : AllRowNames)
        {
            FTableCfg_ItemDecompose Cfg;
            UDTAccessSystem::Get().FindRow(ItemDecomposeTableName, RowName, Cfg);
            Result.Add(Cfg);
        }
        return Result;
    }

    FNeonUltimateSkillData GetUltimateSkillCfgByID(int32 UltimateSkillCfgID)
    {
        FNeonUltimateSkillData SkillCfg;
        FName SkillRowName = FName(String::Conv_IntToString(UltimateSkillCfgID));
        UDTAccessSystem::Get().FindRow(UltimateSkillTableName, SkillRowName, SkillCfg);

        return SkillCfg;
    }

    FNeonHeroSkillData GetNormalSkillCfgByID(int NormalSkillCfgID)
    {
        FName SkillIDStr(String::Conv_IntToString(NormalSkillCfgID));
        FNeonHeroSkillData NormalSkillCfg;
        UDTAccessSystem::Get().FindRow(NormalSkillTableName, SkillIDStr, NormalSkillCfg);

        return NormalSkillCfg;
    }

    // 根据颜色名称获取在UI/UIConfig/DT_ColorCfg表中配置的颜色值。
    FLinearColor GetLinearColorByName(const FName& ColorName)
    {
        FTableCfg_ColorCfg ColorCfg;
        UDTAccessSystem::Get().FindRow(ColorCfgTableName, ColorName, ColorCfg);
        return ColorCfg.Color;
    }

    TSoftObjectPtr<UWorld> GetLevelByName(const FName& LevelName)
    {
        FTableCfg_LevelCfg LevelCfg;
        UDTAccessSystem::Get().FindRow(LevelCfgTableName, LevelName, LevelCfg);
        return LevelCfg.Level;
    }

    FProjectileData GetGrenadeCfgByID(FName GrenadeCfgID)
    {
        FProjectileData GrenadeCfg;
        UDTAccessSystem::Get().FindRow(GrenadeTableName, GrenadeCfgID, GrenadeCfg);

        return GrenadeCfg;
    }

    // 获取所有 WeaponPageTab 配置
    TArray<FWeaponPageTabData> GetAllWeaponPageTabData()
    {
        TArray<FWeaponPageTabData> TabDataList;
        TArray<FName> AllRowNames = GetAllRowNames(WeaponPageTabTableName);
        
        for (auto RowName : AllRowNames)
        {
            FWeaponPageTabData TabData;
            UDTAccessSystem::Get().FindRow(WeaponPageTabTableName, RowName, TabData);
            TabDataList.Add(TabData);
        }
        
        return TabDataList;
    }

    // 根据行名获取 WeaponPageTab 配置
    FWeaponPageTabData GetWeaponPageTabDataByRowName(FName RowName)
    {
        FWeaponPageTabData TabData;
        UDTAccessSystem::Get().FindRow(WeaponPageTabTableName, RowName, TabData);
        return TabData;
    }

    //获取HudTips的高度配置
    FNeonHudTipLocation GetHudTipLocationConfig(const FName& WndName)
    {
        FNeonHudTipLocation LocationConfig;
        bool bSuccess = UDTAccessSystem::Get().FindRow(HudTipLocationName, WndName, LocationConfig);
        if(!bSuccess)
        {
            Error(f"DT_HudTipLocation Has no Config. WndName:{WndName}");
        }
        return LocationConfig;
    }

    FTableCfg_Weapon GetWeaponCfgByID(int32 WeaponCfgID)
    {
        FTableCfg_Weapon WeaponCfg;
        UDTAccessSystem::Get().FindRow(WeaponTableName, FName(String::Conv_IntToString(WeaponCfgID)), WeaponCfg);
        return WeaponCfg;
    }

    FNeonHeroConfig GetHeroConfigByID(int32 HeroCfgID)
    {
        FNeonHeroConfig HeroCfg;
        UDTAccessSystem::Get().FindRow(HeroConfigTableName, FName(String::Conv_IntToString(HeroCfgID)), HeroCfg);
        return HeroCfg;
    }

    bool GetBoxContainTypeIDConfiggByID(int32 TypeID, FBoxContainTypeIDConfig &BoxContainTypeIDConfig)
    {
        bool bSuccess =UDTAccessSystem::Get().FindRow(BoxContainTypeIDConfigName, FName(String::Conv_IntToString(TypeID)), BoxContainTypeIDConfig);
        if(!bSuccess)
        {
            Error(f"DT_BoxContainTypeIDConfig Has no Config. TypeID:{TypeID}");
        }
        return bSuccess;
    }

    FItemTypeCategoryData GetItemTypeCategoryDataByRowName(FName RowName)
    {
        FItemTypeCategoryData Data;
        UDTAccessSystem::Get().FindRow(ItemTypeCategoryDataTableName, RowName, Data);
        return Data;
    }

    FItemTypeCategoryData GetItemTypeCategoryDataByID(int32 ID)
    {
        return GetItemTypeCategoryDataByRowName(FName(String::Conv_IntToString(ID)));
    }


    // 遍历 SystemConfigData 表，按每行的 Data.Category 匹配返回（RowName 与 Category 不一定一致）
    FSysConfigData GetSystemConfigDataByCategory(EItemTypeSystemCategory Category)
    {
        TArray<FName> AllRowNames = GetAllRowNames(SystemConfigDataTableName);
        for(auto RowName : AllRowNames)
        {
            FSysConfigData Data;
            UDTAccessSystem::Get().FindRow(SystemConfigDataTableName, RowName, Data);
            if(Data.Category == Category)
            {
                return Data;
            }
        }
        return FSysConfigData();
    }

    // 通过 Category 获取 SystemConfig，再按 ShowItemTypeCategoryIndex 依次取 ItemTypeCategoryData，返回数组
    TArray<FItemTypeCategoryData> GetItemTypeCategoryDataListByCategory(EItemTypeSystemCategory Category)
    {
        TArray<FItemTypeCategoryData> Result;
        FSysConfigData SysConfig = GetSystemConfigDataByCategory(Category);
        for (int32 Index : SysConfig.ShowItemTypeCategoryIndex)
        {
            Result.Add(GetItemTypeCategoryDataByID(Index));
        }
        return Result;
    }

    FTableCfg_GameModeMap GetMapCfgDataByMapID(int32 MapCfgID)
    {
        FTableCfg_GameModeMap RetData;
        FName RowName = FName(String::Conv_IntToString(MapCfgID));
        UDTAccessSystem::Get().FindRow(MapDataTableName, RowName, RetData);

        return RetData;
    }

}