// 枪械数据管理子系统

event void FWeaponDataChangedEvent();

class UNeonWeaponDataSubsystem : UNeonContainerSubsystem
{
	private UNeonDepotDataSubsystem DepotDataMgr = nullptr;
	private UNeonEquipmentSubsystem EquipmentMgr = nullptr;

	private TArray<UItem>OwneWeaponList = TArray<UItem>();
	
	// 调试标志：是否显示所有武器（包括 Show != 1 的武器）
	private bool bDebugShowAllWeapons = false;

	// 调试标志：是否显示所有武器（包括 Show != 1 的武器）
	private bool bDebugShowWeaponRepair = false;
	
	// 存储所有武器数据（已拥有和未拥有）
	private TArray<FWeaponData> AllWeaponDataList;
	
	// 按配置ID映射武器数据（用于快速查找）
	private TMap<int32, FWeaponData> WeaponDataByCfgIDMap;
	
	// 按实例ID映射武器数据（用于快速查找已拥有的武器）
	private TMap<int64, FWeaponData> WeaponDataByInstIDMap;
    
    // 缓存 WeaponCfgID 到 AllWeaponDataList 索引的映射，优化查找性能
    private TMap<int32, int32> WeaponCfgIDToIndexMap;

    // 标记是否已初始化基础数据
    private bool bIsBaseDataInitialized = false;
	
	// 事件
	FWeaponDataChangedEvent WeaponDataChangedEvent;

	UFUNCTION(BlueprintOverride)
	protected void OnPostInit()
	{
		Log("UNeonWeaponDataSubsystem, OnPostInit");
		AllWeaponDataList.Empty();
		WeaponDataByCfgIDMap.Empty();
		WeaponDataByInstIDMap.Empty();
        WeaponCfgIDToIndexMap.Empty();
        bIsBaseDataInitialized = false;

        // 初始化基础武器数据
        _InitBaseWeaponData();
	}

	UFUNCTION(BlueprintOverride)
	protected void OnAllScriptSysteFinishInit()
	{
		Log("UNeonWeaponDataSubsystem, OnAllScriptSysteFinishInit");
		
		// 获取仓库数据子系统
		DepotDataMgr = UNeonClientSysMgr::Get().NeonDepotSys;
		if (IsValid(DepotDataMgr))
		{
			// 监听仓库数据加载完成事件
			DepotDataMgr.InventoryListEvent.AddUFunction(this, n"OnDepotDataLoaded");
			DepotDataMgr.InventoryChangeEvent.AddUFunction(this, n"OnDepotDataChanged");
			
			// 如果仓库数据已经加载，立即更新武器数据
			UItemContainer DepotContainer = DepotDataMgr.GetClientItemContainer();
			if (DepotContainer != nullptr && DepotContainer.ItemList.Num() > 0)
			{
				UpdateWeaponDataFromDepot();
			}
		}
		else
		{
			Warning("UNeonWeaponDataSubsystem, DepotDataMgr is null");
		}
		
		// 获取装备子系统
		EquipmentMgr = UNeonClientSysMgr::Get().NeonEquipmentSys;
		if (IsValid(EquipmentMgr))
		{
			// 监听装备系统事件，当装备状态变化时更新武器数据
			EquipmentMgr.SlotEquipEvent.AddUFunction(this, n"OnEquipmentChanged");
			EquipmentMgr.SlotUnequipEvent.AddUFunction(this, n"OnEquipmentChanged");
			EquipmentMgr.SlotListEvent.AddUFunction(this, n"OnEquipmentChanged");
		}
		else
		{
			Warning("UNeonWeaponDataSubsystem, EquipmentMgr is null");
		}
	}

	UFUNCTION(BlueprintOverride)
	protected void OnPreDestroy()
	{
		Log("UNeonWeaponDataSubsystem, OnPreDestroy");
		
		if (IsValid(DepotDataMgr))
		{
			DepotDataMgr.InventoryListEvent.Unbind(this, n"OnDepotDataLoaded");
			DepotDataMgr.InventoryChangeEvent.Unbind(this, n"OnDepotDataChanged");
		}
		
		if (IsValid(EquipmentMgr))
		{
			EquipmentMgr.SlotEquipEvent.Unbind(this, n"OnEquipmentChanged");
			EquipmentMgr.SlotUnequipEvent.Unbind(this, n"OnEquipmentChanged");
			EquipmentMgr.SlotListEvent.Unbind(this, n"OnEquipmentChanged");
		}
		
		AllWeaponDataList.Empty();
		WeaponDataByCfgIDMap.Empty();
		WeaponDataByInstIDMap.Empty();
		DepotDataMgr = nullptr;
	}

//#region 事件处理

	// 监听仓库数据加载完成事件
	UFUNCTION()
	private void OnDepotDataLoaded(UItemContainer Container)
	{
		UpdateWeaponDataFromDepot();
	}

	// 监听仓库数据变更事件
	UFUNCTION()
	private void OnDepotDataChanged(UItemContainer Container)
	{
		// 记录更新前已拥有的武器配置ID
		TSet<int32> OldOwnedWeaponCfgIDSet;
		for (int32 i = 0; i < AllWeaponDataList.Num(); i++)
		{
			FWeaponData& WeaponData = AllWeaponDataList[i];
			if (WeaponData.ItemData.IsValid_() && WeaponData.WeaponCfgID > 0)
			{
				OldOwnedWeaponCfgIDSet.Add(WeaponData.WeaponCfgID);
			}
		}

		UpdateWeaponDataFromDepot();

		// 统计更新后新获得的武器配置ID
		TArray<int32> NewGetWeaponCfgIDs;
		for (auto WeaponData : AllWeaponDataList)
		{
			if (WeaponData.ItemData.IsValid_() && WeaponData.WeaponCfgID > 0)
			{
				if (!OldOwnedWeaponCfgIDSet.Contains(WeaponData.WeaponCfgID))
				{
					NewGetWeaponCfgIDs.Add(WeaponData.WeaponCfgID);
				}
			}
		}

		// 检测到新获得的武器，打开弹窗显示
		if (NewGetWeaponCfgIDs.Num() > 0)
		{
			// 打开武器获得弹窗（将所有新武器添加到队列）
			_ShowWeaponAcquirePopup(NewGetWeaponCfgIDs);
		}
	}

	// 监听装备状态变更事件（服务器确认装备后触发）
	UFUNCTION()
	private void OnEquipmentChanged()
	{
		Log("UNeonWeaponDataSubsystem, OnEquipmentChanged");
		// 只更新装备状态，不重新加载所有数据
		_UpdateEquippedStatus();
        
        // 重新排序（因为装备状态可能影响排序）
        _SortWeaponDataList(AllWeaponDataList);
		
		// 广播数据变更事件
		WeaponDataChangedEvent.Broadcast();
	}
	
//#endregion 事件处理

//#region 数据更新

	// 从仓库数据更新武器数据
	void UpdateWeaponDataFromDepot()
	{
		if (!IsValid(DepotDataMgr))
		{
			return;
		}

        // 确保基础数据已初始化
        if (!bIsBaseDataInitialized)
        {
            _InitBaseWeaponData();
        }

        // 1. 重置所有数据的拥有状态 (保留配置信息)
        for (int32 i = 0; i < AllWeaponDataList.Num(); i++)
        {
            AllWeaponDataList[i].ItemData = nullptr;
        }
        WeaponDataByInstIDMap.Empty();
        WeaponDataByCfgIDMap.Empty(); 

		// 2. 获取仓库中的武器实例数据（按类型筛选）
		OwneWeaponList = DepotDataMgr.GetItemsByItemType(EItemType::Weapon);
		
        // 3. 遍历仓库数据，通过索引快速更新
		for (auto Item : OwneWeaponList)
		{
			if (Item != nullptr)
			{
				int32 WeaponCfgID = Item.GetItemCfgId();
                
                if (WeaponCfgIDToIndexMap.Contains(WeaponCfgID))
                {
                    int32 Index = WeaponCfgIDToIndexMap[WeaponCfgID];
                    FWeaponData& WeaponData = AllWeaponDataList[Index];

                    WeaponData.ItemData = Item;
					// MaxDurability 和 SortId 已经在 Init 时设置好了，无需重复设置
					
					WeaponDataByInstIDMap.Add(Item.ItemInstId, WeaponData);
                }
			}
		}

        // 4. 重建 CfgID Map (用于快速查询)
        for (auto WeaponData : AllWeaponDataList)
        {
            WeaponDataByCfgIDMap.Add(WeaponData.WeaponCfgID, WeaponData);
        }
		
		// 更新装备状态
		_UpdateEquippedStatus();
		
		// 对武器列表排序（已装备优先，然后已拥有优先，最后按 sortId 排序）
		_SortWeaponDataList(AllWeaponDataList);
		
		// 广播数据变更事件
		WeaponDataChangedEvent.Broadcast();
		
		Log(f"UNeonWeaponDataSubsystem, UpdateWeaponDataFromDepot end, TotalWeapons:{AllWeaponDataList.Num()}");
	}

	// 初始化基础武器数据（仅包含配置信息，默认未拥有）
    private void _InitBaseWeaponData()
    {
        if (bIsBaseDataInitialized) return;

        // 获取所有武器配置ID（从配置表中）
		TArray<FName> AllItemNames = DTConfigUtil::GetAllRowNames(n"Item");
		
		// 遍历所有物品配置，筛选出武器类型
		for (auto ItemName : AllItemNames)
		{
			FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfg(ItemName);
			FTableCfg_Weapon WeaponCfg = DTConfigUtil::GetWeaponCfgByID(ItemCfg.ID);
			
			// 只处理武器类型的物品
			if (ItemCfg.ItemType != EItemType::Weapon)
			{
				continue;
			}
			
			// 创建武器数据（未拥有状态）
			FWeaponData WeaponData = _CreateWeaponData(ItemCfg.ID, nullptr);
			
            // 添加到列表并建立索引
            AllWeaponDataList.Add(WeaponData);
            int32 Index = AllWeaponDataList.Num() - 1;
            WeaponCfgIDToIndexMap.Add(ItemCfg.ID, Index);
			WeaponDataByCfgIDMap.Add(ItemCfg.ID, WeaponData);
		}

        bIsBaseDataInitialized = true;
    }

	// 创建武器数据
	private FWeaponData _CreateWeaponData(int32 WeaponCfgID, UItem ItemData)
	{
		FWeaponData WeaponData = FWeaponData();
		WeaponData.WeaponCfgID = WeaponCfgID;
		WeaponData.ItemData = ItemData;
		
		// 从配置表获取最大耐久度
		FTableCfg_Item ItemCfg = DTConfigUtil::GetItemCfgByID(WeaponCfgID);
		WeaponData.MaxDurability = ItemCfg.MaxDurability;

        // 缓存排序权重
        auto WeaponCfg = DTConfigUtil::GetWeaponCfgByID(WeaponCfgID);
        WeaponData.SortId = WeaponCfg.SortId;
		
		return WeaponData;
	}

	// 获取所有武器数据列表（供 WeaponWndData 等页面数据层使用）
	TArray<FWeaponData> GetAllWeaponDataList() const
	{
		return AllWeaponDataList;
	}

	// 设置调试标志：是否显示所有武器（包括 Show != 1 的武器）
	void SetDebugShowAllWeapons(bool bEnable)
	{
		bDebugShowAllWeapons = bEnable;
		Log(f"UNeonWeaponDataSubsystem::SetDebugShowAllWeapons: {bEnable}");
	}

	// 获取调试标志：是否显示所有武器
	bool GetDebugShowAllWeapons() const
	{
		return bDebugShowAllWeapons;
	}

	
	// 设置调试标志：是否显示所有武器（包括 Show != 1 的武器）
	void SetDebugShowWeaponRepair(bool bEnable)
	{
		bDebugShowWeaponRepair = bEnable;
		Log(f"UNeonWeaponDataSubsystem::SetDebugShowAllWeapons: {bEnable}");
	}

	// 获取调试标志：是否显示所有武器
	bool GetDebugShowWeaponRepair() const
	{
		return bDebugShowWeaponRepair;
	}

	// 请求维修武器
	bool RequestRepairItem(TArray<int32> Positions)
	{
		if (Positions.Num() == 0)
		{
			Warning("UNeonWeaponDataSubsystem::RequestRepairItem Positions is empty");
			return false;
		}

		auto MsgObject = Cast<UCSRepairItemReqObject>(NewObject(this, UCSRepairItemReqObject));
		for (auto Position : Positions)
		{
			if (Position < 0)
			{
				Warning("UNeonWeaponDataSubsystem::RequestRepairItem Invalid Position");
				continue;
			}
			MsgObject.AddGridPos(Position);
		}
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
		return true;
	}

	// 响应维修武器
	void OnReceiveRepairItem(UCSRepairItemRspObject InMsgObj)
	{
		auto ErrCode = InMsgObj.GetErrorCode();
		if (ErrCode != UProtoErrorCode::Success())
		{
			Error(f"武器维修失败, ErrCode:{ErrCode}");
			return;
		}

		// 更新武器数据
		UpdateWeaponDataFromDepot();
	}

//#endregion 数据查询
	private void _UpdateEquippedStatus()
	{
		if (!IsValid(EquipmentMgr))
		{
			return;
		}
		
		// 遍历所有已拥有的武器，检查是否已装备
		for (int32 i = 0; i < AllWeaponDataList.Num(); i++)
		{
			FWeaponData WeaponData = AllWeaponDataList[i];
			
			// 只检查已拥有的武器
			if (WeaponData.ItemData.IsValid_() && WeaponData.WeaponCfgID > 0)
			{	
				// 更新数据
				AllWeaponDataList[i] = WeaponData;
				
				// 更新Map中的数据
				if (WeaponDataByCfgIDMap.Contains(WeaponData.WeaponCfgID))
				{
					WeaponDataByCfgIDMap[WeaponData.WeaponCfgID] = WeaponData;
				}
				if (WeaponData.ItemData.ItemInstId > 0 && WeaponDataByInstIDMap.Contains(WeaponData.ItemData.ItemInstId))
				{
					WeaponDataByInstIDMap[WeaponData.ItemData.ItemInstId] = WeaponData;
				}
			}
			else
			{
				// 未拥有的武器肯定未装备
				AllWeaponDataList[i] = WeaponData;
			}
		}
	}

	// 对武器数据列表排序：已装备优先，然后已拥有优先，最后按 sortId 排序
	private void _SortWeaponDataList(TArray<FWeaponData>& WeaponList)
	{
		// 使用内置排序 (依赖 FWeaponData::opCmp)
        WeaponList.Sort();
        
        // 排序后重建索引映射
        _RebuildWeaponCfgIDToIndexMap();
	}

	// 重建 WeaponCfgID 到 AllWeaponDataList 索引的映射
	private void _RebuildWeaponCfgIDToIndexMap()
	{
		WeaponCfgIDToIndexMap.Empty();
		for (int32 i = 0; i < AllWeaponDataList.Num(); i++)
		{
			int32 WeaponCfgID = AllWeaponDataList[i].WeaponCfgID;
			if (WeaponCfgID > 0)
			{
				WeaponCfgIDToIndexMap.Add(WeaponCfgID, i);
			}
		}
	}

	// 显示武器获得弹窗（将新武器添加到队列）
	private void _ShowWeaponAcquirePopup(TArray<int32> NewWeaponCfgIDs)
	{
		auto WndMgr = UNeonClientSysMgr::Get().GameMainWndMgr;
		if (!IsValid(WndMgr))
		{
			return;
		}

		// 1. 数据暂存到 WndData（如果已有数据，追加到数组后面）
		FName WndName = GameMainWndName::WeaponAcquirePopup;
		UWndData CreatedWndData = WndMgr.GetOrCreateWndData(WndName);
		UWeaponAcquirePopupWndData WndData = Cast<UWeaponAcquirePopupWndData>(CreatedWndData);
		if (WndData != nullptr)
		{
			// 将新武器添加到队列（如果已有数据，追加到数组后面）
			WndData.AddWeaponCfgIDs(NewWeaponCfgIDs);
		}

		// 2. 打开或显示弹窗
		UWeaponAcquirePopup AcquirePopupWnd = Cast<UWeaponAcquirePopup>(WndMgr.GetWnd(WndName));
		if (AcquirePopupWnd != nullptr)
		{
			// 窗口已存在，刷新显示下一个武器
			AcquirePopupWnd.RefreshWeaponDisplay();
			AcquirePopupWnd.Show();
		}
		else
		{
			// 窗口不存在，异步创建
			WndMgr.ShowWndAsync(WndName);
		}
	}

//#endregion 数据更新
}
