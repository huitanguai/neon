UCLASS()
class UWeaponWndData : UWndData
{   
    int32 SelectedWeaponCfgID = -1; // 选中的武器配置ID

    // 当前选中的页签索引
    private int32 _selectTabIndex = 0;
    private int32 _selectWeaponIndex = 0;
    private int32 _selectWeaponGridIndex = 0;

    // WeaponPageTab 配置数据（筛选后的，Show=1的）
    private TArray<FWeaponPageTabData> _weaponPageTabDataArr;
    // 当前显示的武器列表数据
    private TArray<FWeaponData> _currentWeaponList;
    // 当前选中的武器配置ID的所有实例列表（用于武器实例网格）
    private TArray<UItem> _currentWeaponInstanceList;
        // 武器属性数据列表（用于属性列表）
    private TArray<FWeaponFeatureData> _currentWeaponFeatureList;
    

    // 初始化窗口所需的基础数据（页签、Tab 配置等）
    void InitData()
    {
        _InitWeaponPageTabData();
    }

    void ClearData()
    {
        _selectTabIndex = 0;
        _selectWeaponIndex = 0;
        _currentWeaponList.Empty();
        _currentWeaponInstanceList.Empty();
        _currentWeaponFeatureList.Empty();
    }


    int32 GetSelectTabIndex()
    {
        if(_selectTabIndex < 0)
        {
            _selectTabIndex = 0;
        }
        return _selectTabIndex;
    }

    void SetSelectTabIndex(int32 Index)
    {
        _selectTabIndex = Index;
    }

    bool IsSelectTabIndex(int32 Index)
    {
        return _selectTabIndex == Index;
    }

    int32 GetSelectWeaponIndex()
    {
        if(_selectWeaponIndex < 0)
        {
            _selectWeaponIndex = 0;
        }
        return _selectWeaponIndex;
    }

    void SetSelectWeaponIndex(int32 Index)
    {
        _selectWeaponIndex = Index;
                // 从 _currentWeaponList 获取武器数据（支持未解锁的武器）
        auto WeaponData = GetWeaponDataByIndex(Index);
        auto WeaponItemData = WeaponData.ItemData;
        // 获取选中武器的配置ID（从未解锁武器也能获取）
        if(WeaponItemData.IsValid_())
        {
            SelectedWeaponCfgID = WeaponData.ItemData.GetItemCfgId();
        }
        else
        {
            // 未解锁的武器：从 WeaponData 获取配置ID
            SelectedWeaponCfgID = WeaponData.WeaponCfgID;
        }
        
        // 从仓库获取该配置ID的所有实例
        UNeonDepotDataSubsystem DepotDataMgr = UNeonClientSysMgr::Get().NeonDepotSys;
        if(IsValid(DepotDataMgr))
        {
            _currentWeaponInstanceList = DepotDataMgr.GetDepotItemListByCfgID(SelectedWeaponCfgID);
        }
        else
        {
            _currentWeaponInstanceList.Empty();
        }
    }

    bool IsSelectWeaponIndex(int32 Index)
    {
        return _selectWeaponIndex == Index;
    }

    int32 GetSelectWeaponGridIndex()
    {
        if(_selectWeaponGridIndex < 0)
        {
            _selectWeaponGridIndex = 0;
        }
        return _selectWeaponGridIndex;
    }

    void SetSelectWeaponGridIndex(int32 Index)
    {
        _selectWeaponGridIndex = Index;
    }

    bool IsSelectWeaponGridIndex(int32 Index)
    {
        return _selectWeaponGridIndex == Index;
    }  

    UItem GetWeaponInstanceByIndex(int32 Index)
    {
        if(_currentWeaponInstanceList.IsValidIndex(Index))
        {
            return _currentWeaponInstanceList[Index];
        }
        return nullptr;
    }

    int32 GetWeaponInstanceCount()
    {
        return _currentWeaponInstanceList.Num();
    }

    TArray<int32> GetWeaponInstancePositions()
    {
        TArray<int32> Positions;
        for(auto Instance : _currentWeaponInstanceList)
        {
            Positions.Add(Instance.GetItemPos());
        }
        return Positions;
    }

    FWeaponFeatureData GetWeaponFeatureDataByIndex(int32 Index)
    {
        if(_currentWeaponFeatureList.IsValidIndex(Index))
        {
            return _currentWeaponFeatureList[Index];
        }
        return FWeaponFeatureData();
    }

    int32 GetWeaponFeatureListCount()
    {
        return _currentWeaponFeatureList.Num();
    }

    int32 GetCurrentSelectedWeaponPos()
    {
        if(_currentWeaponInstanceList.IsValidIndex(_selectWeaponGridIndex))
        {
            return _currentWeaponInstanceList[_selectWeaponGridIndex].GetItemPos();
        }
        return -1;
    }

//#region WeaponPageTabData
    private void _InitWeaponPageTabData()
    {
        // 直接从配置表读取 WeaponPageTab 配置
        TArray<FWeaponPageTabData> AllTabData = DTConfigUtil::GetAllWeaponPageTabData();
        
        // 筛选 Show = 1 的配置
        _weaponPageTabDataArr.Empty();
        for (auto TabData : AllTabData)
        {
            if (TabData.Show == 1)
            {
                _weaponPageTabDataArr.Add(TabData);
            }
        }
        
        // 按 SortId 排序
        _weaponPageTabDataArr.Sort();
    }

    int32 GetWeaponPageTabDataCount()
    {
        return _weaponPageTabDataArr.Num();
    }

    FWeaponPageTabData GetWeaponPageTabDataByIndex(int32 Index)
    {
        if(_weaponPageTabDataArr.IsValidIndex(Index))
        {
            return _weaponPageTabDataArr[Index];
        }
        return FWeaponPageTabData();
    }

    FText GetWeaponPageTabNameByWeaponCfgID(int32 WeaponCfgID)
    {
        if(WeaponCfgID > 0)
        {
             // 获取 WeaponAdditionalData
            auto WeaponAdditionalData = DTConfigUtil::GetWeaponAdditionalDataByID(WeaponCfgID);
            for(auto TabData : _weaponPageTabDataArr)
            {
                if(TabData.ShowWeaponIds.Contains(WeaponAdditionalData.AdditionWeaponIndex))
                {
                    return TabData.TabName;
                }
            }
        }
         return FText();
    }
//#endregion WeaponPageTabData


//#region WeaponList
    // 根据当前选中的 Tab 索引刷新武器列表数据
    void RefreshWeaponList()
    {
        _currentWeaponList.Empty();
        
        // 如果没有选中的 tab，返回空列表
        if (_selectTabIndex < 0)
        {
            return;
        }
    
        // 获取当前选中的 tab 配置
        FWeaponPageTabData CurTabData = GetWeaponPageTabDataByIndex(_selectTabIndex);
        
        // 获取武器数据子系统
        UNeonWeaponDataSubsystem WeaponDataSys = UNeonClientSysMgr::Get().NeonWeaponDataSys;
        if (!IsValid(WeaponDataSys))
        {
            return;
        }
        
        // 获取所有武器数据列表
        TArray<FWeaponData> AllWeaponDataList = WeaponDataSys.GetAllWeaponDataList();
        
        // 检查是否包含 -1 (所有类型)
        bool bContainsAll = CurTabData.ShowWeaponIds.Contains(-1);
        
        // 遍历所有数据，筛选符合当前 Tab 的武器
        for (auto WeaponData : AllWeaponDataList)
        {
            if (WeaponData.WeaponCfgID <= 0) continue;
            
            auto WeaponAdditionalData = DTConfigUtil::GetWeaponAdditionalDataByID(WeaponData.WeaponCfgID);
            auto WeaponCfgData = DTConfigUtil::GetWeaponCfgByID(WeaponData.WeaponCfgID);
            
            // 必须检查 Show == 1（除非启用了调试模式显示所有武器）
            bool bDebugShowAll = false;
            if (IsValid(WeaponDataSys))
            {
                bDebugShowAll = WeaponDataSys.GetDebugShowAllWeapons();
            }

            if (!bDebugShowAll && WeaponCfgData.IsShow != 1) continue;
            
            // 如果包含 -1，则不需要检查类型匹配；否则需要检查类型匹配
            if (bContainsAll || CurTabData.ShowWeaponIds.Contains(WeaponAdditionalData.AdditionWeaponIndex))
            {
                _currentWeaponList.Add(WeaponData);
            }
        }
    }

    void ClearWeaponList()
    {
        _currentWeaponList.Empty();
    }

    FWeaponData GetWeaponDataByIndex(int32 Index)
    {
        if(_currentWeaponList.IsValidIndex(Index))
        {
            return _currentWeaponList[Index];
        }
        return FWeaponData();
    }

    int32 GetWeaponListCount()
    {
        return _currentWeaponList.Num();
    }
    
    // 获取武器属性列表（用于UI显示）
    void RefreshWeaponFeatureList(FWeaponData WeaponData)
    {
        _currentWeaponFeatureList.Empty();
        
        int32 WeaponCfgID = WeaponData.WeaponCfgID;
        if(WeaponCfgID <= 0)
        {
            return;
        }
        
        // 获取武器数据资源
        UNeonShootWeaponDataAsset ShootWeaponDataAsset = Cast<UNeonShootWeaponDataAsset>(Neon::GetNeonWeaponDataAssetByItemID(WeaponCfgID));
        UNeonRocketDataAsset RocketDataAsset = Cast<UNeonRocketDataAsset>(Neon::GetNeonWeaponDataAssetByItemID(WeaponCfgID));
        auto WeaponCfgData = DTConfigUtil::GetWeaponCfgByID(WeaponCfgID);
        
        // 获取投射物定义（用于火箭类型武器）
        UProjectileDefinition GrenadeProjectileDef = nullptr;
        UProjectileFragment_Damage ProjectileFragmentDamage = nullptr;
        bool bIsProjectileWeapon = false;
        
        if(RocketDataAsset != nullptr)
        {
            FName RocketID = RocketDataAsset.GrenadeRegistryID.ItemName;
            GrenadeProjectileDef = DTConfigUtil::GetGrenadeCfgByID(RocketID).GrenadeDefinitionClass.GetDefaultObject();
        }
        
        if(GrenadeProjectileDef != nullptr)
        {
            ProjectileFragmentDamage = Cast<UProjectileFragment_Damage>(GrenadeProjectileDef.FindFragmentByClass(UProjectileFragment_Damage.Get()));
            bIsProjectileWeapon = true;
        }
        
        // 计算各项属性值
        float HitDamage = 0.0f;
        if(bIsProjectileWeapon && ProjectileFragmentDamage != nullptr)
        {
            HitDamage = ProjectileFragmentDamage.HitParams.HitBaseDamage;
        }
        else if(ShootWeaponDataAsset != nullptr)
        {
            HitDamage = ShootWeaponDataAsset.Damage;
        }

        float ExplosionDamage = 0.0f;
        if(bIsProjectileWeapon && ProjectileFragmentDamage != nullptr)
        {
            ExplosionDamage = ProjectileFragmentDamage.ExplosionParams.BaseDamage;
        }
        else if(ShootWeaponDataAsset != nullptr && ShootWeaponDataAsset.DamageMultiTypeTag.MatchesTag(FGameplayTag::RequestGameplayTag(n"Damage.Hero.Grenade.Default.Inner")))
        {
            ExplosionDamage = ShootWeaponDataAsset.Damage; //爆炸伤害=直击伤害 （这种情况下爆炸伤害显示“ - ”即可）
        }
        
        int32 MaxMagazine = WeaponCfgData.MagazineSize;
        float Recoil = ShootWeaponDataAsset != nullptr ? ShootWeaponDataAsset.MaxRecoilSumY_Rlx : 0.0f;
        float FireSpeed = (ShootWeaponDataAsset != nullptr && ShootWeaponDataAsset.FireInterVal > 0.0f) ? (60.0f / ShootWeaponDataAsset.FireInterVal) : 0.0f;
        int32 PenetrationLevel = WeaponCfgData.PenetrationLevel;
        float Ergonomics = WeaponCfgData.Ergonomics;
        
        // 按顺序添加属性：伤害、容量、后坐力、射速、穿透、耐久度
        FWeaponFeatureData FeatureData;
        
        // 1. 伤害
        if(HitDamage > 0.0f)
        {
            FeatureData.Title = Text::Conv_TextToString(NeonL10N::GetCodeText("WeaponDetail_HitDamage"));
            FeatureData.Value = String::Conv_IntToString(Math::RoundToInt(HitDamage));
            FeatureData.bShowProgressBar = false;
            FeatureData.ProgressPercent = 0.0f;
            _currentWeaponFeatureList.Add(FeatureData);
        }

        // 2. 爆炸伤害
        if(ExplosionDamage >= 0.0f)
        {
            FeatureData.Title = Text::Conv_TextToString(NeonL10N::GetCodeText("WeaponDetail_ExplosionDamage"));
            FeatureData.Value = String::Conv_IntToString(Math::RoundToInt(ExplosionDamage));
            FeatureData.bShowProgressBar = false;
            FeatureData.ProgressPercent = 0.0f;
            _currentWeaponFeatureList.Add(FeatureData);
        }   
        
        // 3. 容量
        if(MaxMagazine >= 0)
        {
            FeatureData.Title = Text::Conv_TextToString(NeonL10N::GetCodeText("MagazineSize"));
            FeatureData.Value = String::Conv_IntToString(MaxMagazine);
            FeatureData.bShowProgressBar = false;
            FeatureData.ProgressPercent = 0.0f;
            _currentWeaponFeatureList.Add(FeatureData);
        }
        
        // 4. 后坐力
        if(Recoil >= 0.0f)
        {
            FeatureData.Title = Text::Conv_TextToString(NeonL10N::GetCodeText("WeaponDetail_Recoil"));
            FeatureData.Value = String::Conv_IntToString(Math::RoundToInt(Recoil));
            FeatureData.bShowProgressBar = false;
            FeatureData.ProgressPercent = 0.0f;
            _currentWeaponFeatureList.Add(FeatureData);
        }
        
        // 5. 射速
        if(FireSpeed >= 0.0f)
        {
            FeatureData.Title = Text::Conv_TextToString(NeonL10N::GetCodeText("WeaponDetail_FireSpeed"));
            FeatureData.Value = String::Conv_IntToString(Math::RoundToInt(FireSpeed));
            FeatureData.bShowProgressBar = false;
            FeatureData.ProgressPercent = 0.0f;
            _currentWeaponFeatureList.Add(FeatureData);
        }
        
        // 6. 穿透
        if(PenetrationLevel >= 0)
        {
            FeatureData.Title = Text::Conv_TextToString(NeonL10N::GetCodeText("WeaponDetail_PenetrationLevel"));
            FText PenetrationText = ItemCommonUtils::GetWeaponAttackLevelText(PenetrationLevel);
            FeatureData.Value = PenetrationText.ToString();
            FeatureData.bShowProgressBar = false;
            FeatureData.ProgressPercent = 0.0f;
            _currentWeaponFeatureList.Add(FeatureData);
        }
        
        // 7. 耐久度（需要显示进度条）
        UNeonWeaponDataSubsystem WeaponDataSys = UNeonClientSysMgr::Get().NeonWeaponDataSys;
        if (!IsValid(WeaponDataSys))
        {
            return;
        }
        if(WeaponDataSys.GetDebugShowWeaponRepair() && WeaponData.MaxDurability > 0 && WeaponData.ItemData.IsValid_())
        {
            FeatureData.Title = Text::Conv_TextToString(NeonL10N::GetCodeText("WeaponDetail_Durable"));
            FeatureData.Value = String::Conv_IntToString(WeaponData.ItemData.CurDurability) + "/" + String::Conv_IntToString(WeaponData.MaxDurability);
            FeatureData.bShowProgressBar = true;
            FeatureData.ProgressPercent = float32(WeaponData.ItemData.CurDurability) / float32(WeaponData.MaxDurability);
            _currentWeaponFeatureList.Add(FeatureData);
        }

        // 8. 人机工效
        if(Ergonomics >= 0.0f)
        {
            FeatureData.Title = Text::Conv_TextToString(NeonL10N::GetCodeText("WeaponDetail_Ergonomics"));
            FeatureData.Value = String::Conv_IntToString(Math::RoundToInt(Ergonomics));
            FeatureData.bShowProgressBar = false;
            FeatureData.ProgressPercent = 0.0f;
            _currentWeaponFeatureList.Add(FeatureData);
        }
    }
//#endregion WeaponList
}