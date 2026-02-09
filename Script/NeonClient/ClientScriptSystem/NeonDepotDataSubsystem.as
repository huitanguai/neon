event void FDepotInventoryListEvent(UItemContainer Container);
event void FDepotAutoSortContainerEvent(UItemContainer Container);
event void FDepotInventoryChangeEvent(UItemContainer Container);
event void FDepotInventoryBatchSellItemEvent(UInventoryItemInfoObject ItemInfoObj);

class UNeonDepotDataSubsystem : UNeonContainerSubsystem
{
	private TArray<FText> TabTextDataList;
	private TArray<FCommonTabItemLv2CfgData> TabItemDataArr;
	private TSet<EItemDetailType> _ForbidSellTypes;

	private UItemContainer DepotItemContainer;

	FDepotInventoryListEvent InventoryListEvent;	 // 仓库物品列表
	FDepotAutoSortContainerEvent AutoSortListEvent;	 // 自动整理仓库
	FDepotInventoryChangeEvent InventoryChangeEvent; // 增量变更
	FDepotInventoryBatchSellItemEvent BatchSellItemEvent;

	private int32 DepotCapacity = 150;						 // 背包容量

	const float _SortItemCDTimeSec = 2.0f;
	private float _LastSortItemTimeStamp = 0.0f; 

	UFUNCTION(BlueprintOverride)
	protected void OnPostInit()
	{
		Log("UNeonDepotDataSubsystem, OnPostInit");
		DepotItemContainer = NewObject(this, UItemContainer);

		// 20260118， 解除限制：武器禁止出售
		// _ForbidSellTypes.Add(EItemDetailType::Small_Weapon);
		// _ForbidSellTypes.Add(EItemDetailType::Heavy_Weapon);
		// _ForbidSellTypes.Add(EItemDetailType::Throwable_Weapon);
		
		_CreateDepotTabData();


	}

	UFUNCTION(BlueprintOverride)
	protected void OnAllScriptSysteFinishInit()
	{
		Log("UNeonDepotDataSubsystem, OnAllScriptSysteFinishInit");
	}

	UFUNCTION(BlueprintOverride)
	protected void OnPreDestroy()
	{
		Log("UNeonDepotDataSubsystem, OnPreDestroy");
	}


	private void _CreateDepotTabData()
	{
		_InitTabTextList();
		TabItemDataArr.Empty();
		int32 Index = 0;
		for (auto TmpTxt : TabTextDataList)
		{
			FCommonTabItemLv2CfgData ItemData = FCommonTabItemLv2CfgData();
			ItemData.TabItemName = TmpTxt;
			ItemData.Index = Index;
			TabItemDataArr.Add(ItemData);
			Index++;
		}
	}


	private void _InitTabTextList()
	{
		TabTextDataList.Empty();
		TabTextDataList.Add(NeonL10N::GetCodeText("AllType"));
		TabTextDataList.Add(NeonL10N::GetCodeText("Weapon"));
		TabTextDataList.Add(NeonL10N::GetCodeText("Projectile"));
		TabTextDataList.Add(NeonL10N::GetCodeText("Medical"));
		TabTextDataList.Add(NeonL10N::GetCodeText("Depot_Tab_Loot"));
	}

	/**Server物品数据-Client物品数据 */
	private FInventoryItemInfo _GetInventoryItem(UInventoryItemInfoObject S_ItemInfo)
	{
		FInventoryItemInfo C_ItemInfo;
		if (S_ItemInfo !=nullptr)
		{
			C_ItemInfo.ItemCfgID = S_ItemInfo.GetItemCfgID();
			C_ItemInfo.ItemInstanceID = S_ItemInfo.GetItemInstanceID();
			C_ItemInfo.ItemNum = S_ItemInfo.GetItemNum();
			C_ItemInfo.Position = S_ItemInfo.GetPosition();
			C_ItemInfo.CurDurability = S_ItemInfo.GetDurability();
			C_ItemInfo.Equipped = S_ItemInfo.GetEquipped();
            C_ItemInfo.CurMaxDurability = S_ItemInfo.GetMaxDurability();
			
			Log(f"_GetInventoryItem ItemCfgID:{C_ItemInfo.ItemCfgID} InstID:{C_ItemInfo.ItemInstanceID} ItemNum:{C_ItemInfo.ItemNum} ItemPos:{C_ItemInfo.Position} CurDurability:{C_ItemInfo.CurDurability} CurMaxDurability:{C_ItemInfo.CurMaxDurability}");
		}
		
		return C_ItemInfo;
	}

	/**Server物品数据-Client物品数据 */
	private TObjectPtr<UItem> _GetItem(UInventoryItemInfoObject S_Item)
	{
		TObjectPtr<UItem> C_Item = NewObject(this, UItem);
		if (S_Item !=nullptr)
		{
			C_Item.Get().InitItem(S_Item.GetItemInstanceID(), S_Item.GetItemCfgID(), S_Item.GetItemNum(), S_Item.GetPosition(), S_Item.GetDurability(), S_Item.GetEquipped(), S_Item.GetMaxDurability());
		}
		
		return C_Item;
	}

	//获取仓库文本列表
	TArray<FCommonTabItemLv2CfgData> GetDepotTabData()
	{
		if (TabItemDataArr.IsEmpty())
			_CreateDepotTabData();
		return TabItemDataArr;
	}

	//获取仓库小类型物品列表
	TArray<UItem> GetItemListByItemDetailType(EItemDetailType InItemDetailType)
	{
		TArray<UItem> ItemList;
		if (DepotItemContainer.ItemList.Num() == 0)
		{
			Warning("UNeonDepotDataSubsystem GetItemListByItemDetailType ItemList is Empty");
			return ItemList;
		}
		for (auto ItemRef : DepotItemContainer.ItemList)
		{
			if (ItemRef.Get().GetItemDetailType() == InItemDetailType)
			{
				ItemList.Add(ItemRef.Get());
			}
		}

		Log(f"UNeonDepotDataSubsystem GetItemListByItemDetailType ItemList:{ItemList.Num()}");
		return ItemList;
	}

	// 获取仓库中某个CfgID对应的物品的数量。ps: 多个格子中的物品会累加
	// 兼容货币
	int32 GetDepotItemNumByCfgId(int32 ItemCfgId)
	{
		if(DepotItemContainer == nullptr || DepotItemContainer.ItemList.Num() == 0) return 0;

		if(ItemCfgId == DTConfigUtil::CommonMoneyItemCfgID)
		{
			return ClientGameUitls::GetMoneyCount(EMoneyType::Common);
		}
		int32 TotalNum = 0;
        for(auto ItemRef : DepotItemContainer.ItemList)
        {
            if(ItemRef.Get() !=nullptr && ItemRef.Get().GetItemCfgId() == ItemCfgId)
            {
				TotalNum += ItemRef.Get().GetItemNum();
            }
        }

        return TotalNum;
	}


	//获取仓库中某个CfgID对应的物品列表
	TArray<UItem> GetDepotItemListByCfgID(int32 ItemCfgId)
	{
		TArray<UItem> ItemList;
        for(auto ItemRef : DepotItemContainer.ItemList)
        {
            if(ItemRef.Get() !=nullptr && ItemRef.Get().GetItemCfgId() == ItemCfgId)
            {
                ItemList.Add(ItemRef.Get());
            }
        }
        return ItemList;
	}

	//获取仓库容器所有数据
	UItemContainer GetClientItemContainer()
	{
		return DepotItemContainer;
	}

	//获取仓库所有物品列表
	TArray<UItem> GetAllItems() const
	{
		TArray<UItem> ItemList;
        for(auto ItemRef : DepotItemContainer.ItemList)
        {
			auto Item = ItemRef.Get();
            if(Item !=nullptr)
            {
                ItemList.Add(Item);
            }
        }
        return ItemList;
	}

	//通过小类型集合获取物品列表
	TArray<UItem> GetItemsByDetailType(TSet<EItemDetailType> TargetDetailTypes)
    {
        TArray<UItem> ItemList;
        for(auto ItemRef : DepotItemContainer.ItemList)
        {
            if(ItemRef.Get() !=nullptr && TargetDetailTypes.Contains(ItemRef.Get().GetItemDetailType()))
            {
                ItemList.Add(ItemRef.Get());
            }
        }
        return ItemList;
    }

	//通过物品大类型获取物品列表
	TArray<UItem> GetItemsByItemType(EItemType ItemType)
	{
		TArray<UItem> ItemList;
		for(auto ItemRef : DepotItemContainer.ItemList)
		{
			if(ItemRef.Get() !=nullptr && ItemRef.Get().GetItemType() == ItemType)
			{
				ItemList.Add(ItemRef.Get());
			}
		}
		return ItemList;
	}

	//通过物品大类型集合获取物品列表
	TArray<UItem> GetItemsByItemTypes(TSet<EItemType> TargetItemTypes)
	{
		TArray<UItem> ItemList;
		for(auto ItemRef : DepotItemContainer.ItemList)
		{
			if(ItemRef.Get() !=nullptr && TargetItemTypes.Contains(ItemRef.Get().GetItemType()))
			{
				ItemList.Add(ItemRef.Get());
			}
		}
		return ItemList;
	}

	//通过仓库物品唯一ID获取物品
    UItem GetItemByInstID(int64 ItemInstID)
    {
		if(DepotItemContainer !=nullptr && DepotItemContainer.InstID2ItemMap.Contains(ItemInstID))
		{
			return DepotItemContainer.InstID2ItemMap[ItemInstID].Get();
		}

        return nullptr;
    }

	//获取仓库背包容量
	int32 GetDepotCapacity()
	{
		FTableCfg_ItemContainer ItemContainerCfg = DTConfigUtil::GetItemContainerCfgByID(int(EItemContainerType::WareHouse));
		DepotCapacity = ItemContainerCfg.CapacityLimit;

		// Test
		DepotCapacity = 150;
		
		return DepotCapacity;
	}
// #region 仓库协议收发
	bool CheckCanSellItem(UItem Item) const
	{
		if(Item == nullptr || Item.ItemInstId == 0 || Item.ItemNum == 0 ) return false;

		// 武器不能售卖
		auto eDetailType = Item.GetItemDetailType();
		if(_ForbidSellTypes.Contains(eDetailType))
		{
			return false;
		}

		// 装备中的物品不可售卖
		if(Item.Equipped)
		{
			return false;
		}

		return true;
	}

	// 请求出售仓库中的某个物品
	bool RequestSellItem(int64 ItemInstID, int32 SellCount)
	{
		auto Item = GetItemByInstID(ItemInstID);
		if(Item != nullptr)
		{
			if(SellCount <= Item.ItemNum)
			{
				auto MsgObject = Cast<UC2SSellItemFromDepotByPosMsgObject>(NewObject(this, UC2SSellItemFromDepotByPosMsgObject));
				MsgObject.SetGridPos(Item.ItemPos);
				MsgObject.SetCount(SellCount);
				ClientGameUitls::SendPbMesgToGameServer(MsgObject);
				return true;
			}
		}

		return false;
	}

	// 请求批量出售仓库中的物品
	bool RequestBatchSellItem(TArray<UItem> ItemDataArr)
	{
		if (DepotItemContainer.ItemList.Num() == 0 || ItemDataArr.Num() == 0)
		{
			Log("RequestBatchSellItem No Goods Can be Sold");
			return false;
		}

		auto MsgObject = Cast<UC2SInventoryBatchSellItemMsgObject>(NewObject(this, UC2SInventoryBatchSellItemMsgObject));
		for(auto Item : ItemDataArr)
		{
			if(CheckCanSellItem(Item))
			{
				MsgObject.AddGridPos(Item.GetItemPos());
			}
		}

		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
		return true;
	}

	// 请求批量出售仓库中的物品
	bool RequestBatchSellItem(TArray<int> ItemData)
	{
		if (DepotItemContainer.ItemList.Num() == 0 || ItemData.Num() == 0)
		{
			Log("RequestBatchSellItem No Goods Can be Sold");
			return false;
		}

		auto MsgObject = Cast<UC2SInventoryBatchSellItemMsgObject>(NewObject(this, UC2SInventoryBatchSellItemMsgObject));
		for(auto Item : ItemData)
		{
			MsgObject.AddGridPos(Item);
		}

		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
		return true;
	}

	// 响应批量出售
	void OnReceiveBatchSellItem(US2CInventoryBatchSellItemMsgObject InMsgObj)
	{
		auto ErrCode = InMsgObj.GetErrorCode();
		if (ErrCode != UProtoErrorCode::Success())
		{
			Error(f"物品出售失败, ErrCode:{ErrCode}");
			if(ErrCode == UProtoErrorCode::ItemCannotSell())
			{
				auto TipText = NeonL10N::GetCodeText("SellItem_FailCosItemCannotSell");
            	//auto ItemName = DTConfigUtil::GetItemCfgByID(packet.GetItemCfgID()).Name;
				ClientGameUitls::ShowCommonTips(TipText);
			}
			return;
		}
		BatchSellItemEvent.Broadcast(InMsgObj.MutableItem());
	}

	// 请求仓库物品列表
	void RequestInitDepotItemList()
	{
		UC2SInventoryItemListReadMsgObject MsgObject = Cast<UC2SInventoryItemListReadMsgObject>(NewObject(this, UC2SInventoryItemListReadMsgObject));
		int Type = int(EItemContainerType::WareHouse);
		MsgObject.SetType(Type);
		Log(f"RequestInitDepotItemList Depot: {Type}");
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	// 请求整理仓库
	void RequestSortInventoryList(bool ShowTipsIfFailed = true)
	{
		// 防止频繁点击。
		auto NowTime = ClientTimeUtils::GetCurServerWorldTime();
		if(NowTime - _LastSortItemTimeStamp < _SortItemCDTimeSec)
		{
			if(ShowTipsIfFailed)
			{
				ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("ClickFrequently"));
			}
			return;
		}
		_LastSortItemTimeStamp = NowTime;

		UC2SInventorySortMsgObject MsgObject = Cast<UC2SInventorySortMsgObject>(NewObject(this, UC2SInventorySortMsgObject));
		int Type = int(EItemContainerType::WareHouse);
		MsgObject.SetType(Type);
		Log(f"RequestSortInventoryList Depot: {Type}");
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	// 响应仓库物品
	void OnReceiveInventoryList(US2CInventoryItemListReadMsgObject InMsgObj)
	{
		EItemContainerType Type = EItemContainerType(InMsgObj.GetType());
		if (Type != EItemContainerType::WareHouse)
			return;

		int Len = InMsgObj.SizeInventoryItemList();
		Log(f"OnReceiveInventoryList Depot: {Len}");
		if (Len == 0)
		{
			Warning(f"OnReceiveInventoryList Depot Num:{Len}");
			return;
		}

		TArray<FInventoryItemInfo> InventoryInfoList;
		for (int32 i = 0; i < Len; i++)
		{
			UInventoryItemInfoObject ItemInfo = InMsgObj.GetInventoryItemList(i);
			if (ItemInfo != nullptr)
			{
				FInventoryItemInfo ItemData = _GetInventoryItem(ItemInfo);
				InventoryInfoList.Add(ItemData);
			}
		}

		DepotItemContainer.InitContainerData(InMsgObj.GetType(), InventoryInfoList);

		// 广播
		InventoryListEvent.Broadcast(DepotItemContainer);
	}

	// 仓库物品变更请求
	void OnReceiveInventoryItemListNotify(US2CInventoryItemListNotifyObject InMsgObj)
	{
		EItemContainerType Type = EItemContainerType(InMsgObj.GetType());
		if (Type != EItemContainerType::WareHouse)
			return;

		int Len = InMsgObj.SizeInventoryItemList();
		Log(f"OnReceiveInventoryItemListNotify Depot: {Len}");
		if (Len == 0)
		{
			Warning(f"OnReceiveInventoryItemListNotify Depot Num:{Len}");
			return;
		}

		// 比对物品的数量是否变化
		for (int32 i = 0; i < Len; i++)
		{
			UInventoryItemInfoObject ItemInfo = InMsgObj.GetInventoryItemList(i);
			if (ItemInfo != nullptr)
			{
				TObjectPtr<UItem> Item = _GetItem(ItemInfo);
				int64 ItemInstanceID = ItemInfo.GetItemInstanceID();
				int32 ItemNum = ItemInfo.GetItemNum();
				int32 ItemPos = ItemInfo.GetPosition();
				if(DepotItemContainer.InstID2ItemMap.Contains(ItemInstanceID))
				{
					if(ItemNum > 0)
					{
						DepotItemContainer.InstID2ItemMap[ItemInstanceID] = Item;
					}
					else
					{
						DepotItemContainer.InstID2ItemMap.Remove(ItemInstanceID);
					}
				}
				else
				{
					if(Item !=nullptr) 
					{
						DepotItemContainer.InstID2ItemMap.Add(ItemInstanceID, Item);
					}
				}
			}
		}

		DepotItemContainer.ItemList.Empty();
		DepotItemContainer.InstID2ItemMap.GetValues(DepotItemContainer.ItemList);
		// 广播
		InventoryChangeEvent.Broadcast(DepotItemContainer);
	}

	// 物品整理请求
	void OnReceiveInventorySortMsg(US2CInventorySortMsgObject InMsgObj)
	{
		EItemContainerType Type = EItemContainerType(InMsgObj.GetType());
		if (Type != EItemContainerType::WareHouse)
			return;

		int Len = InMsgObj.SizeInventoryItemList();
		Log(f"OnReceiveInventorySortMsg Depot: {Len}");
		if (Len == 0)
		{
			Warning(f"OnReceiveInventorySortMsg Depot Num:{Len}");
			return;
		}

		TArray<FInventoryItemInfo> InventoryInfoList;
		for (int32 i = 0; i < Len; i++)
		{
			UInventoryItemInfoObject ItemInfo = InMsgObj.GetInventoryItemList(i);
			if (ItemInfo != nullptr)
			{
				FInventoryItemInfo ItemData = _GetInventoryItem(ItemInfo);
				InventoryInfoList.Add(ItemData);
			}
		}

		DepotItemContainer.InitContainerData(InMsgObj.GetType(), InventoryInfoList);

		// 广播
		InventoryListEvent.Broadcast(DepotItemContainer);
	}

// #endregion 仓库协议收发
}