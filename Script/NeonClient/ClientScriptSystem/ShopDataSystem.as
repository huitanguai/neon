event void BatchItemPurchaseSuccessEvent(TArray<FPurchaseItemData> SuccessList);
event void BatchItemPurchaseFailedEvent(TArray<FPurchaseItemData> FailedList);
event void FOnShopItemListDataChangedEvent();

struct FShopItemQueryData
{
	int32 GoodsCfgID = 0;
	int32 ItemCfgID = 0;
	int32 ShopCfgID = 0;
	int32 MaxCanBuyCount = 0;

	// 需要比较运算符用于排序 (Angelscript通常支持这种方式排序数组)
	// 如果不支持，可能需要传入一个比较用的Lambda/委托
	int opCmp(const FShopItemQueryData& Other) const
	{
		
		EItemQuality Quality = DTConfigUtil::GetItemCfgByID(ItemCfgID).Quality;
		EItemQuality OtherQuality =DTConfigUtil::GetItemCfgByID(Other.ItemCfgID).Quality;
		int32 Price = DTConfigUtil::GetShopItemCfgByGoodsID(GoodsCfgID).Price;
		int32 OtherPrice = DTConfigUtil::GetShopItemCfgByGoodsID(Other.GoodsCfgID).Price;

		// 第一步：比较品质（红色>金色>紫色>蓝色>绿色>白色，降序排列）
		// 假设 Quality 字段为整数/枚举，值越大品质越高（Red>Gold>Purple>Blue>Green>White）
		if (Quality != OtherQuality)
		{
			// 当前物品品质更高：返回 -1（表示当前物品应排在 Other 前面）
			// 当前物品品质更低：返回 1（表示当前物品应排在 Other 后面）
			return Quality < OtherQuality ? -1 : 1;
		}

		// 第二步：品质相同，比较基础币价值（价值高>价值低，降序排列）
		// 假设 BaseCoinValue 字段为整数/浮点，代表基础币价值
		if (Price != OtherPrice)
		{
			return Price < OtherPrice ? -1 : 1;
		}

		// 第三步：品质和价值都相同，比较物品ID（ID大>ID小，降序排列）
		// 假设 GoodsCfgID 字段为物品配置ID，对应需求中的Item ID
		if (GoodsCfgID != Other.GoodsCfgID)
		{
			return GoodsCfgID > Other.GoodsCfgID ? -1 : 1;
		}

		// 所有字段都相同，返回 0（表示两个对象排序优先级一致）
		return 0;
	}

};

/** 商城数据管理器 */
class UShopDataSystem : UScriptSystemBase
{
	int DefaultShopCfgID = 1;//10001001;
	private const FName _ShopItemTableName = n"ShopItem";
	private const FName _NPCTableName = n"NPC";

	private TMap<int32, int32> _GoodsID2MaxBuyNum; // 纪录某个商品配置的最多可以买多少次
	private TMap<int32, int32> _GoodsID2CurBuyNum; // 纪录某个商品当前已经购买了多少次。

	private TMap<int64, int32> _ItemQueryID2GoodsID;

	private TMap<int32, int32> _GoodsID2ItemID;							  // GoodsID--->物品ID， 缓存读表结果
	private TMap<int32, int32> _GoodsID2ShopID;							  // GoodsID--->商店ID, 缓存读表结果

	TArray<FPurchaseItemData> BatchPurchseSuccessList; // 批量购买成功列表
	TArray<FPurchaseItemData> BatchPurchseFailedList;  // 批量购买失败列表

	TArray<FNPCConfigurationData> NPCDataList;  // NPC数据表

	BatchItemPurchaseSuccessEvent BatchPurchaseSuccessEvent;
	BatchItemPurchaseFailedEvent BatchPurchaseFailedEvent;
	FOnShopItemListDataChangedEvent OnShopItemListDataChanged;

	UNeonShoppingCartSubsystem NeonShoppingCartSys;
	UNeonCombatPrePackSubsystem NeonCombatPrePackSys;

	UFUNCTION(BlueprintOverride)
	protected void OnPostInit()
	{
		NeonShoppingCartSys = UNeonClientSysMgr::Get().NeonShoppingCartSys;
		NeonCombatPrePackSys = UNeonClientSysMgr::Get().NeonCombatPrePackSys;
		InitCachData();
	}

	UFUNCTION(BlueprintOverride)
	protected void OnPreDestroy()
	{
	}

	private int64 _MakeItemQueryID(int32 ItemCfgID, int32 ShopCfgID) const
	{
		auto QueryID = int64(ShopCfgID);
		return (QueryID << 32) + ItemCfgID;
	}

	private void InitCachData()
	{
		_GoodsID2MaxBuyNum.Empty();
		_GoodsID2ItemID.Empty();
		_GoodsID2ShopID.Empty();
		_ItemQueryID2GoodsID.Empty();

		// 读表，读取每种物品最多可以卖多少个。
		auto DTReadSys = UDTAccessSystem::Get();
		auto AllItemStrID = DTReadSys.GetAllRowNames(_ShopItemTableName);
		for (const auto& ItemStrID : AllItemStrID)
		{
			FTableCfg_ShopItem ItemData;
			DTReadSys.FindRow(_ShopItemTableName, ItemStrID, ItemData);
			_GoodsID2MaxBuyNum.Add(ItemData.ID, ItemData.SellCount);
			_GoodsID2ItemID.Add(ItemData.ID, ItemData.ItemID);
			
			_GoodsID2ShopID.Add(ItemData.ID, ItemData.ShopID);

			// 建立方向索引
			auto QueryID = _MakeItemQueryID(ItemData.ItemID, 0);//ItemData.ShopID);
			_ItemQueryID2GoodsID.Add(QueryID, ItemData.ID);
		}


		auto AllNPCItemStrID = DTReadSys.GetAllRowNames(_NPCTableName);
		for (const auto& ItemStrID : AllNPCItemStrID)
		{
			FTableCfg_NPC ItemData;
			DTReadSys.FindRow(_NPCTableName, ItemStrID, ItemData);

			FNPCConfigurationData NPCData;
			NPCData.NPCID = ItemData.ID;
			NPCData.NPCName = ItemData.NPCName;
			NPCData.NPCSmallIcon = ItemData.NPCSmallIcon;
			NPCData.NPCLargeIcon = ItemData.NPCLargeIcon;
			NPCDataList.Add(NPCData);
		}
	}

	// 设置当前商人ID.
	void SetDefaultShopCfgID(int32 ShopCfgID)
	{
		DefaultShopCfgID = ShopCfgID;
	}

	// 根据商品ID获取物品CfgID.
	int32 GetItemIDByGoodsID(int32 GoodsCfgID) const
	{
		int32 ItemCfgID = 0;
		_GoodsID2ItemID.Find(GoodsCfgID, ItemCfgID);
		return ItemCfgID;
	}

	// 在指定的商店中查询指定的物品对应的商品ID，如果商店中没有配置该物品，则返回0.
	// int32 GetItemGoodsIDInShop(int32 ItemCfgID, int32 FromShopCfgID) const
	// {
	// 	auto QueryID = _MakeItemQueryID(ItemCfgID, FromShopCfgID);

	// 	int32 ItemGoodsID = 0;
	// 	if (_ItemQueryID2GoodsID.Find(QueryID, ItemGoodsID))
	// 	{
	// 		return ItemGoodsID;
	// 	}

	// 	return 0;
		
	// }

	// 在指定的商店中查询指定的物品对应的商品ID，如果商店中没有配置该物品，则返回0.
	int32 GetItemGoodsIDInShop(int32 ItemCfgID) const
	{
		auto QueryID = _MakeItemQueryID(ItemCfgID, 0);

		int32 ItemGoodsID = 0;
		if (_ItemQueryID2GoodsID.Find(QueryID, ItemGoodsID))
		{
			return ItemGoodsID;
		}

		return 0;
		
	}

	// 查询某个物品当前可以购买的最大数量
	int32 GetGoodsItemMaxCanBuyCount(int32 ItemGoodsCfgID) const
	{
		int32 MaxBuyNum = 0;
		if (_GoodsID2MaxBuyNum.Find(ItemGoodsCfgID, MaxBuyNum))
		{
			int32 CurBuyNum = 0;
			_GoodsID2CurBuyNum.Find(ItemGoodsCfgID, CurBuyNum);
			return MaxBuyNum >= CurBuyNum ? MaxBuyNum - CurBuyNum : 0;
		}

		return 0;
	}

	// 从指定的商店查询指定物品的数据
	FShopItemQueryData QueryItemDataInShop(int32 ItemCfgID, int32 FromShopCfgID) const
	{
		FShopItemQueryData QueryData;
		QueryData.ItemCfgID = ItemCfgID;
		QueryData.ShopCfgID = FromShopCfgID;
		QueryData.GoodsCfgID = 0; // goodsCfgID为0代表物品不是商店中的一个商品!

		auto ItemGoodsID = GetItemGoodsIDInShop(ItemCfgID);
		if (ItemGoodsID != 0)
		{
			QueryData.GoodsCfgID = ItemGoodsID;
			QueryData.MaxCanBuyCount = GetGoodsItemMaxCanBuyCount(ItemGoodsID);
		}

		return QueryData;
	}

	// 从指定的商店中查询所有的物品的数据
	TArray<FShopItemQueryData> QueryAllItemDataInShop(int FromShopCfgID) const
	{
		TArray<FShopItemQueryData> QueryResultList;
		for (auto& Kvp : _GoodsID2ShopID)
		{
			auto nCurShopCfgID = Kvp.GetValue();
			if (FromShopCfgID == nCurShopCfgID)
			{
				auto GoodsID = Kvp.GetKey();
				auto ItemCfgID = _GoodsID2ItemID[GoodsID];
				auto nMaxCanBuyCount = GetGoodsItemMaxCanBuyCount(GoodsID);
				FShopItemQueryData QueryData;
				QueryData.GoodsCfgID = GoodsID;
				QueryData.ItemCfgID = ItemCfgID;
				QueryData.ShopCfgID = nCurShopCfgID;
				QueryData.MaxCanBuyCount = nMaxCanBuyCount;
				QueryResultList.Add(QueryData);
			}
		}
		// ========== 新增：商店物品排序逻辑（品质>基础币价值>物品ID） ==========
		// 使用Lambda表达式作为排序谓词，实现自定义优先级排序
		QueryResultList.Sort();
		return QueryResultList;
	}

	// 在所有的商店中查询指定物品的数据。bSkipIfSoldOut为true代表商店中没有库存（不可售卖）时跳过。
	TArray<FShopItemQueryData> QueryDataByItemCfgIDInAllShops(int32 TargetItemCfgID, bool bSkipIfSoldOut /*卖光了*/ = true) const
	{
		TArray<FShopItemQueryData> QueryResultList;
		for (auto& Kvp : _GoodsID2ItemID)
		{
			auto ItemGoodsID = Kvp.GetKey();
			auto ItemCfgID = Kvp.GetValue();
			if (ItemCfgID == TargetItemCfgID)
			{
				auto nMaxCanBuyCount = GetGoodsItemMaxCanBuyCount(ItemGoodsID);
				if (nMaxCanBuyCount > 0 || !bSkipIfSoldOut)
				{
					FShopItemQueryData QueryData;
					QueryData.GoodsCfgID = ItemGoodsID;
					QueryData.ItemCfgID = ItemCfgID;
					QueryData.ShopCfgID = _GoodsID2ShopID[ItemGoodsID];
					QueryData.MaxCanBuyCount = nMaxCanBuyCount;
					QueryResultList.Add(QueryData);
				}
			}
		}

		return QueryResultList;
	}

	// 在商店系统中查询指定类型物品的数据。FromShopCfgID为0代表在所有的商店中进行查询，bSkipIfSoldOut为true代表商店中没有库存（不可售卖）时跳过。
	TArray<FShopItemQueryData> QueryDataByItemDetailTypeInShops(const TSet<EItemDetailType>& TargetItemType, int32 FromShopCfgID = 0, bool bSkipIfSoldOut /*卖光了*/ = true) const
	{
		TArray<FShopItemQueryData> QueryResultList;
		auto DTReadSys = UDTAccessSystem::Get();
		for (auto& Kvp : _GoodsID2ShopID)
		{
			auto nCurShopCfgID = Kvp.GetValue();
			if (FromShopCfgID == 0 || FromShopCfgID == nCurShopCfgID)
			{
				auto GoodsID = Kvp.GetKey();
				auto ItemCfgID = _GoodsID2ItemID[GoodsID];
				auto ItemSubType = DTConfigUtil::GetItemCfgByID(ItemCfgID).DetailType;
				if (TargetItemType.Contains(ItemSubType))
				{
					auto nMaxCanBuyCount = GetGoodsItemMaxCanBuyCount(GoodsID);
					if (nMaxCanBuyCount > 0 || !bSkipIfSoldOut)
					{
						FShopItemQueryData QueryData;
						QueryData.GoodsCfgID = GoodsID;
						QueryData.ItemCfgID = ItemCfgID;
						QueryData.ShopCfgID = nCurShopCfgID;
						QueryData.MaxCanBuyCount = nMaxCanBuyCount;
						QueryResultList.Add(QueryData);
					}
				}
			}
		}

		return QueryResultList;
	}

	// 检查在商店中是否可以购买指定数量的物品
	bool CheckCanBuyInShop(int32 ItemGoodsID, int32 BuyCount, bool ShowTipsIfFailed = true, int32 InSLotId = -1)
	{
		if(ItemGoodsID == 0 || !_GoodsID2ShopID.Contains(ItemGoodsID))
		{
			Error(f"CheckCanBuyInShop()接口调用异常，非法GoodsID:{ItemGoodsID}");
			return false;
		}

		// 数量检查
		auto MaxCanBuyNum = GetGoodsItemMaxCanBuyCount(ItemGoodsID);
		if (MaxCanBuyNum < BuyCount)
		{
			Log(f"无法完成购买商品(GoodsID:{ItemGoodsID}, Count:{BuyCount}), 商店剩余物品数量不足，剩余:{MaxCanBuyNum}!");
			if (ShowTipsIfFailed)
			{
				ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("BuyItem_FailByLackShopCount"));
			}
			return false;
		}

		// 金币检查
		auto ShopItemCfg = DTConfigUtil::GetShopItemCfgByGoodsID(ItemGoodsID);
		auto TotalCostMoney = ShopItemCfg.Price * BuyCount;
		auto CurHaveMoney = ClientGameUitls::GetMoneyCount(EMoneyType::Common);
		
		if (CurHaveMoney < TotalCostMoney)
		{
			Log(f"无法购买商品(GoodsID:{ItemGoodsID}, Count:{BuyCount}, 单价:{ShopItemCfg.Price}), 剩余金币不足 ,拥有货币:{CurHaveMoney}, 需要货币:{TotalCostMoney}!");
			if (ShowTipsIfFailed)
			{
				ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("BuyItem_FailByLackMoney"));
			}
			return false;
		}

		int32 CartTotalCost = TotalCostMoney + UNeonClientSysMgr::Get().NeonShoppingCartSys.GetTotalCartValue();
		//如果槽位上最大携带数量唯一，且已有预购数据需减掉，再计算
		FSlotItemInfo LocalSlotItemInfo = UNeonClientSysMgr::Get().NeonEquipmentSys.GetLocalSlotItemInfoBySlotID(InSLotId);
        if(LocalSlotItemInfo.ItemID != -1)
        {
			int32 MaxCarryQty = UNeonClientSysMgr::Get().NeonEquipmentSys.GetMaxCarryQtyByItemID(LocalSlotItemInfo.ItemID);
			int32 ItemCountInCart = UNeonClientSysMgr::Get().NeonShoppingCartSys.GetItemCountInCart(LocalSlotItemInfo.ItemID);
			if(MaxCarryQty == 1 && ItemCountInCart > 0)
			{
				int32 PreSlotItemPrice = UNeonClientSysMgr::Get().NeonShoppingCartSys.GetItemPriceByID(LocalSlotItemInfo.ItemID);
            	CartTotalCost -= PreSlotItemPrice;
			}
        }
        int32 TicketCost = UNeonClientSysMgr::Get().NeonRoomMgrSys.GetCurRoomTicketCost();
        if(CartTotalCost + TicketCost > CurHaveMoney)
        {   
			FText Str1 = NeonL10N::GetCodeText("MoneyNotEngouhForCart");
            if(TicketCost > 0)
            {
				Log(f"无法购买商品(GoodsID:{ItemGoodsID}, Count:{BuyCount}, 单价:{ShopItemCfg.Price}), 预留门票和预购商品后，剩余金币不足 ,拥有货币:{CurHaveMoney}, 需要货币:{CartTotalCost + TicketCost}!");
				Str1 = ViewUtil::GetCodeText("MoneyNotEnoughForTicket");
                Str1 = FText::Format(Str1, FText::FromString(String::Conv_IntToString(TicketCost)));
            }
			
			if(ShowTipsIfFailed)
			{
				ClientGameUitls::ShowCommonTips(Str1);
			}
			return false;
        }

		// 持有数量限制检查
		auto ItemCfg = DTConfigUtil::GetItemCfgByID(ShopItemCfg.ItemID);
		auto MaxHoldCount = ItemCfg.Quantityforsalesss;
		auto CurHoldCount = ClientGameUitls::GetItemOwnCountInTotalByCfgID(ShopItemCfg.ItemID);

		if(CurHoldCount + BuyCount > MaxHoldCount)
		{
			Log(f"无法购买商品(GoodsID:{ItemGoodsID}, Count:{BuyCount}), 超出持有上限 ,当前仓库已经拥有数量:{CurHoldCount}, 物品最大持有数量:{MaxHoldCount}!");
			if(ShowTipsIfFailed)
			{
				ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("BuyItem_FailByOverMaxHoldCount"));
			}
			return false;
		}

		return true;
	}


	// 向服务器请求初始的商城数据。
	void RequestShopInitDataFromServer()
	{
		auto MsgObject = Cast<UC2SShopPurchaseRecordListReadMsgObject>(NewObject(this, UC2SShopPurchaseRecordListReadMsgObject));
		MsgObject.SetShopID(0);
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	void OnReceiveInitPurchaseRecordListData(US2CShopPurchaseRecordListReadMsgObject InMsgObj)
	{
		// 从mesg中解析出当前哪些商品已经买了多少个。
		_GoodsID2CurBuyNum.Empty();
		auto ErrCode = InMsgObj.GetErrorCode();
		if (ErrCode != 0)
		{
			Error(f"OnReceivePurchaseRecordData, ErrorCode:{ErrCode}");
			return;
		}

		int Len = InMsgObj.SizePurchaseRecordList();
		for (int i = 0; i < Len; i++)
		{
			auto PurchaseInfo = InMsgObj.GetPurchaseRecordList(i);
			_GoodsID2CurBuyNum.Add(PurchaseInfo.GetGoodsID(), PurchaseInfo.GetPurchaseCount());
		}

		// 测试
		// Log(f"GetItemIDByGoodsID(10001)={GetItemIDByGoodsID(10001)}");
		// Log(f"GetItemGoodsIDInShop(50101601, 10001001)={GetItemGoodsIDInShop(50101601, 10001001)}");
		// Log(f"GetGoodsItemMaxCanBuyCount(10001)={GetGoodsItemMaxCanBuyCount(10001)}");
		// Log(f"QueryItemDataInShop(50101601, 10001001).GoodsID={QueryItemDataInShop(50101601, 10001001).GoodsCfgID}");
		// Log(f"QueryAllItemDataInShop(10001001).Num() = {QueryAllItemDataInShop(10001001).Num()}");

		// TArray<EItemDetailType> TargetItemType;
		// TargetItemType.Add(EItemDetailType::Small_Weapon_Bullet);
		// TargetItemType.Add(EItemDetailType::Heavy_Weapon_Bullet);
		// Log(f"QueryDataByItemDetailTypeInShops(BulletType, 0, true).Num() = {QueryDataByItemDetailTypeInShops(TargetItemType, 0, true).Num()}");
		// Log(f"QueryDataByItemDetailTypeInShops(BulletType, 0, false).Num() = {QueryDataByItemDetailTypeInShops(TargetItemType, 0, false).Num()}");
		// Log(f"QueryDataByItemDetailTypeInShops(BulletType, 999999, true).Num() = {QueryDataByItemDetailTypeInShops(TargetItemType, 999999, true).Num()}");
	}

	// 请求从商城购买一个物品
	bool RequestBuyOneItemFromShop(int32 ItemCfgID, int32 BuyCount, int32 FromShopID, bool ShowTipsIfFailed = true)
	{
		if (BuyCount <= 0)
			return false;

		auto ItemGoodsID = GetItemGoodsIDInShop(ItemCfgID);
		if (ItemGoodsID == 0)
			return false;

		return RequestBuyOneGoodItem(ItemGoodsID, BuyCount, ShowTipsIfFailed);
	}

	// 请求从商城购买一个商品品
	bool RequestBuyOneGoodItem(int32 ItemGoodsID, int32 BuyCount, bool ShowTipsIfFailed = true)
	{
		if(!CheckCanBuyInShop(ItemGoodsID, BuyCount, ShowTipsIfFailed))
		{
			return false;
		}

		// send mesg
		auto MsgObject = Cast<UC2SShopItemPurchaseMsgObject>(NewObject(this, UC2SShopItemPurchaseMsgObject));
		MsgObject.SetGoodsID(ItemGoodsID);
		MsgObject.SetCount(BuyCount);
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);

		return true;
	}

	void OnReceiveBuyOneItemFromShopMesg(US2CShopItemPurchaseMsgObject InMsgObj)
	{
		auto ErrCode = InMsgObj.GetErrorCode();
		auto GoodsID = InMsgObj.GetGoodsID();
		auto BuyCount = InMsgObj.GetCount();
		if (ErrCode != 0)
		{
			Warning(f"从商城购买物品(GoodsID:{GoodsID}, count:{BuyCount})失败，ErrCode:{ErrCode}");
			return;
		}

		//商城已下架提示
		if(ErrCode == 1200)
		{
			auto RawText = NeonL10N::GetCodeText("1200");
			ClientGameUitls::ShowCommonTips(RawText);
			Warning(f"从商城购买物品(GoodsID:{GoodsID}, count:{BuyCount})失败，商品已下架");
			return;
		}

		auto PurchaseInfo = InMsgObj.MutableItemPurchaseRecord();
		auto ItemGoodsID = PurchaseInfo.GetGoodsID();
		auto TotalBuyCount = PurchaseInfo.GetPurchaseCount();
		_GoodsID2CurBuyNum.Add(ItemGoodsID, TotalBuyCount);
		Log(f"成功从商城购买物品, ItemGoodsID:{ItemGoodsID}, CurBuyCount:{BuyCount}, TotalBuyCount:{TotalBuyCount}");


		auto ItemName = DTConfigUtil::GetItemCfgByID(_GoodsID2ItemID[GoodsID]).Name;
		if(BuyCount == 1)
		{
			auto RawText = NeonL10N::GetCodeText("BuyItem_SuccFinishBuyOneItem");
			ClientGameUitls::ShowCommonTips(FText::Format(RawText, ItemName));
		}
		else
		{
			auto RawText = NeonL10N::GetCodeText("BuyItem_SuccFinishBuyManyItems");
			ClientGameUitls::ShowCommonTips(FText::Format(RawText, ItemName, BuyCount));
		}

		OnShopItemListDataChanged.Broadcast();
	}

	/**批量购买协议-请求*/
	void RequestC2SShopBatchItemPurchaseMsg()
	{
		if (NeonShoppingCartSys.ItemIDToCartInfoDic.Num() == 0)
			return;

		UC2SShopBatchItemPurchaseMsgObject MsgObject = Cast<UC2SShopBatchItemPurchaseMsgObject>(NewObject(this, UC2SShopBatchItemPurchaseMsgObject));
		for (auto& Elem : NeonShoppingCartSys.ItemIDToCartInfoDic)
		{
			//只关心要买的商品
			auto ItemGoodsID = GetItemGoodsIDInShop(Elem.GetKey());//GetItemGoodsIDInShop(Elem.GetKey(), DefaultShopCfgID);
			if (ItemGoodsID != 0)
			{
				FTableCfg_ShopItem ShopCfg = DTConfigUtil::GetShopItemCfgByGoodsID(ItemGoodsID);
				int32 ItemCount = Elem.GetValue().Count;
				auto Obj = MsgObject.AddParams();
				Obj.SetCount(ItemCount);
				Obj.SetShopID(ShopCfg.ShopID);
				Obj.SetGoodsID(ShopCfg.ID);
			}
		}

		if (MsgObject.IsNull_())
		{
			Warning(f"RequestC2SShopBatchItemPurchaseMsg MsgObject is NUll");
			return;
		}

		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	/**批量购买协议-回包 */
	void OnReceiveS2CShopBatchItemPurchaseMsg(US2CShopBatchItemPurchaseMsgObject InMsgObj)
	{
		int32 ErrorCode = InMsgObj.GetErrorCode();
		if (ErrorCode != UProtoErrorCode::Success())
		{
			Warning(f"OnReceiveS2CShopBatchItemPurchaseMsg ErrorCode:{ErrorCode}");
			ClientGameUitls::ShowErrorCodeTip(ErrorCode);
			return;
		}

		int32 PurchaseSuccessLen = InMsgObj.SizeSuccessList();
		int32 PurchaseFailedLen = InMsgObj.SizeFailureList();
		Log(f"OnReceiveS2CShopBatchItemPurchaseMsg SuccessLen:{PurchaseSuccessLen} FailedLen:{PurchaseFailedLen}");

		// 更新购买记录
		int32 ShopItemBuyRecordLen = InMsgObj.SizePurchaseRecordList();
		for(int32 i = 0; i < ShopItemBuyRecordLen; ++i)
		{
			auto BuyRecordObj = InMsgObj.GetPurchaseRecordList(i);
			auto ItemGoodsID = BuyRecordObj.GetGoodsID();
			auto TotalBuyCount = BuyRecordObj.GetPurchaseCount();
			_GoodsID2CurBuyNum.Add(ItemGoodsID, TotalBuyCount);
			Log(f"成功从商城批量购买物品, ItemGoodsID:{ItemGoodsID}, TotalBuyCount:{TotalBuyCount}");
		}

		// 成功列表
		BatchPurchseSuccessList.Empty();
		for (int32 i = 0; i < PurchaseSuccessLen; ++i)
		{
			UShopItemPurchaseParamObject ItemInfo = InMsgObj.GetSuccessList(i);
			if (ItemInfo != nullptr)
			{
				int32 GoodID = ItemInfo.GetGoodsID();
				int32 ShopID = ItemInfo.GetShopID();
				int32 Count = ItemInfo.GetCount();
				Log(f"OnReceiveS2CShopBatchItemPurchaseMsg Success! GoodID:{GoodID} ShopID:{ShopID} Count:{Count}");
				FPurchaseItemData ItemData = FPurchaseItemData(GoodID, ShopID, Count);
				BatchPurchseSuccessList.Add(ItemData);
			}
		}
		BatchPurchaseSuccessEvent.Broadcast(BatchPurchseSuccessList);

		// 失败列表
		BatchPurchseFailedList.Empty();
		for (int32 i = 0; i < PurchaseFailedLen; ++i)
		{
			UShopItemPurchaseParamObject ItemInfo = InMsgObj.GetFailureList(i);
			if (ItemInfo != nullptr)
			{
				int32 GoodID = ItemInfo.GetGoodsID();
				int32 ShopID = ItemInfo.GetShopID();
				int32 Count = ItemInfo.GetCount();
				auto ItemName = DTConfigUtil::GetItemCfgByID(_GoodsID2ItemID[GoodID]).Name;
				auto RawText = NeonL10N::GetCodeText("BuyFailed");
				ClientGameUitls::ShowCommonTips(FText::Format(RawText, ItemName));
				Error(f"OnReceiveS2CShopBatchItemPurchaseMsg Failed! GoodID:{GoodID} ShopID:{ShopID} Count:{Count}");
				FPurchaseItemData ItemData = FPurchaseItemData(GoodID, ShopID, Count);
				BatchPurchseFailedList.Add(ItemData);
			}
		}
		BatchPurchaseFailedEvent.Broadcast(BatchPurchseFailedList);

		if(PurchaseSuccessLen > 0)
		{
			OnShopItemListDataChanged.Broadcast();
		}
	}

	/**下架商品列表-请求*/
	void RequestC2SShopGoodsShelvesOffListReadMsg()
	{
		UC2SShopGoodsShelvesOffListReadMsgObject MsgObject = Cast<UC2SShopGoodsShelvesOffListReadMsgObject>
		(NewObject(this, UC2SShopGoodsShelvesOffListReadMsgObject));
		MsgObject.SetShopID(0);
		ClientGameUitls::SendPbMesgToGameServer(MsgObject);
	}

	/**下架商品列表-回包 */
	void OnReceiveS2CShopGoodsShelvesOffListReadMsg(US2CShopGoodsShelvesOffListReadMsgObject InMsgObj)
	{
		int32 ErrorCode = InMsgObj.GetErrorCode();
		if (ErrorCode != UProtoErrorCode::Success())
		{
			Warning(f"OnReceiveS2CShopGoodsShelvesOffListReadMsg ErrorCode:{ErrorCode}");
			ClientGameUitls::ShowErrorCodeTip(ErrorCode);
			return;
		}
		
		InitCachData();

		TArray<int32> TempArr;
		for(int i = 0; i < InMsgObj.SizeGoodsIDList(); i++)
		{
			int32 OffGoodID = InMsgObj.GetGoodsIDList(i);
			TempArr.Add(OffGoodID);
			_GoodsID2ShopID.Remove(OffGoodID);
			_GoodsID2ItemID.Remove(OffGoodID);
		}

		OnShopItemListDataChanged.Broadcast();
	}

}