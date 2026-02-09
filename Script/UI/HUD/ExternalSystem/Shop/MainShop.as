enum EShopFuncType
{
	eBuyFromShop,
	eSaleFromDepot,
};

enum EShopItemType
{
	eAll,
	eWeapon,
	eBullet,
	eCureHp, // 药品
	eSkill,	 // 技能物品
};

// 商城UI主界面
class UShopMain : UWndBase
{
	private UBuyItemFromShop WBP_Store_BuyFrame;

	private USaleItemToShop WBP_Store_SaleFrame;

	ULoopScrollGrid ListItemContainer;

	// UPROPERTY(BindWidget)
	// private UDynamicEntryBox ListFuncTab;

	// UPROPERTY(BindWidget)
	// private ULoopAutoSizeScrollBox ListMerchantTab;

	// UPROPERTY(BindWidget)
	// private UDynamicEntryBox ListItemTypeTab;

	private UImage ImgIconCurrency;

	private UButton BtnSortOut;

	UPROPERTY(BindWidgetAnim, Transient)
	private UWidgetAnimation AnimStart;

	private TArray<UShopTabItemLv1> _ShopFuncTabs;
	private TArray<UCommonTabItemLv2> _ItemTypeTabs;
	private UCommonTabItemLv2 _SkillTypeTabUI;

	private EShopFuncType _eCurFuncType = EShopFuncType::eBuyFromShop;
	private EShopItemType _eCurItemType = EShopItemType::eAll;

	private int32 _CurSelectDataIndex = -1;
	private TArray<FShopItemQueryData> _AllShopItems;
	private TArray<int32> _CachedShopItemGoodsCfgIDSeq;
	private TArray<UItem> _AllDepotItems;

	private TSet<EItemDetailType> _TargetWeaponType;
	private TSet<EItemDetailType> _TargetBulletType;
	private TSet<EItemDetailType> _TargetCureHpType;
	private TSet<EItemDetailType> _TargetSkillType;

	private const int32 _ItemCountPerRow = 4;

	UFUNCTION(BlueprintOverride)
	private void OnCreated()
	{
		WBP_Store_BuyFrame = Cast<UBuyItemFromShop>(UMGWidget.FindChildWidget(n"WBP_Store_BuyFrame"));
		WBP_Store_SaleFrame = Cast<USaleItemToShop>(UMGWidget.FindChildWidget(n"WBP_Store_SaleFrame"));
		ListItemContainer = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"ListItemContainer"));
		// ListFuncTab = Cast<UDynamicEntryBox>(UMGWidget.FindChildWidget(n"ListFuncTab"));
		// ListMerchantTab = Cast<ULoopAutoSizeScrollBox>(UMGWidget.FindChildWidget(n"ListMerchantTab"));
		// ListItemTypeTab = Cast<UDynamicEntryBox>(UMGWidget.FindChildWidget(n"ListItemTypeTab"));
		BtnSortOut = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnSortOut"));

		BtnSortOut.SetVisibility(ESlateVisibility::Collapsed);

		_InitFuncTabUI();

		_InitItemTypeTabUI();

		_TargetWeaponType.Add(EItemDetailType::Small_Weapon);
		_TargetWeaponType.Add(EItemDetailType::Heavy_Weapon);
		_TargetWeaponType.Add(EItemDetailType::Throwable_Weapon);

		_TargetBulletType.Add(EItemDetailType::Small_Weapon_Bullet);
		_TargetBulletType.Add(EItemDetailType::Heavy_Weapon_Bullet);

		_TargetCureHpType.Add(EItemDetailType::Basic_CureHp);

		_TargetSkillType.Add(EItemDetailType::Ultimate_Skill);
		_TargetSkillType.Add(EItemDetailType::Character_Skill_Q);

		ListItemContainer.OnRefreshItemByStep.AddUFunction(this, FName("_UpdateShopItemByData"));
		// ListItemContainer.bDelayLoad = false;

		ClientGameUitls::SetMoneyIconBrush(ImgIconCurrency, EMoneyType::Common);

		//Cast<UButton>(UMGWidget.FindChildWidget(n"BtnBack")).OnClicked.AddUFunction(this, n"_OnClickBackBtn");

		BtnSortOut.OnClicked.AddUFunction(this, n"_OnClickDepotItemSortBtn");
		BtnSortOut.OnHovered.AddUFunction(this, n"_OnHoverAtSortBtn");
		BtnSortOut.OnUnhovered.AddUFunction(this, n"_OnUnHoverAtSortBtn");

	}

	UFUNCTION(BlueprintOverride)
	private void OnShow()
	{
		//HUDUtil::ShowMouseAndFocusWidget(this.UMGWidget);
 

		auto ClientSysMgr = UNeonClientSysMgr::Get();
		ClientSysMgr.UIDataObserveSys.AddListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this, n"_OnMoneyDataChange");
		ClientSysMgr.ShopDataSys.OnShopItemListDataChanged.AddUFunction(this, n"_OnShopItemListDataChanged");
		ClientSysMgr.NeonDepotSys.InventoryListEvent.AddUFunction(this, n"_OnDepotItemListDataChanged");

		_CurSelectDataIndex = -1;

		_eCurFuncType = EShopFuncType::eBuyFromShop;
		_UpdateOnFuncTypeChanged();

		_eCurItemType = EShopItemType::eAll;
		_UpdateOnItemTypeChanged();

		_UpdateItemListDataAndUI();

		ClientSysMgr.ShopDataSys.RequestC2SShopGoodsShelvesOffListReadMsg();

		HUDUtil::PlayOpenSound(UMGWidget);
	}

	UFUNCTION(BlueprintOverride)
	private void OnHide()
	{
		auto ClientSysMgr = UNeonClientSysMgr::Get();

		ClientSysMgr.UIDataObserveSys.RemoveListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this);
		ClientSysMgr.ShopDataSys.OnShopItemListDataChanged.UnbindObject(this);
		ClientSysMgr.NeonDepotSys.InventoryListEvent.UnbindObject(this);

		HUDUtil::PlayCloseSound(UMGWidget);
	}


	UFUNCTION()
	private void _OnClickDepotItemSortBtn()
	{
		if (_eCurFuncType == EShopFuncType::eSaleFromDepot)
		{
			auto DepotDataSys = UNeonClientSysMgr::Get().NeonDepotSys;
			DepotDataSys.RequestSortInventoryList();
		}
	}

	UFUNCTION()
	private void _OnHoverAtSortBtn()
	{
		FCommonHoverTipData TipData;
		TipData.TxtContent = NeonL10N::GetCodeText("AutoSortDepot");
		ClientGameUitls::ShowCommonHoverTips(TipData);
	}

	UFUNCTION()
	private void _OnUnHoverAtSortBtn()
	{
		ClientGameUitls::HideCommonHoverTips();
	}

	UFUNCTION()
	private void _OnShopItemListDataChanged()
	{
		if (_eCurFuncType == EShopFuncType::eBuyFromShop)
		{
			// 商店的物品卖完了，列表中的item数量也不会变。
			// _CurSelectDataIndex = -1;
			// WBP_Store_BuyFrame.ShowWithEmpty();

			_UpdateItemListDataAndUI(false);
		}
	}

	UFUNCTION()
	private void _OnDepotItemListDataChanged(UItemContainer Container)
	{
		if (_eCurFuncType == EShopFuncType::eSaleFromDepot)
		{
			_UpdateItemListDataAndUI(false);
		}
	}

	void SwitchFuncType(EShopFuncType eNewType)
	{
		if (eNewType != _eCurFuncType)
		{
			Log(f"SwitchFuncType, Old:{_eCurFuncType}, New:{eNewType}");
			_eCurFuncType = eNewType;
			_CurSelectDataIndex = -1;
			_AllShopItems.Empty();
			_AllDepotItems.Empty();

			_UpdateOnFuncTypeChanged();
			_UpdateItemListDataAndUI();
		}
	}

	void SwitchItemType(EShopItemType eNewType)
	{
		if (eNewType != _eCurItemType)
		{
			Log(f"SwitchItemType, Old:{_eCurItemType}, New:{eNewType}");
			_eCurItemType = eNewType;
			_CurSelectDataIndex = -1;

			_UpdateOnItemTypeChanged();

			_UpdateItemListDataAndUI();
		}
	}

	private void _UpdateOnFuncTypeChanged()
	{
		WBP_Store_BuyFrame.SetVisibility(_eCurFuncType == EShopFuncType::eBuyFromShop ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		WBP_Store_SaleFrame.SetVisibility(_eCurFuncType == EShopFuncType::eSaleFromDepot ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);

		WBP_Store_BuyFrame.ShowWithEmpty();
		WBP_Store_SaleFrame.ShowWithEmpty();

		for (auto& TabItemUI : _ShopFuncTabs)
		{
			TabItemUI.SetSelectState(int32(_eCurFuncType) == TabItemUI.GetTabIndex());
		}

		//_SkillTypeTabUI.SetVisibility(_eCurFuncType == EShopFuncType::eBuyFromShop ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		// 切换到不能显示技能的分页时，要强行调整一下。
		if (_eCurFuncType != EShopFuncType::eBuyFromShop && _eCurItemType == EShopItemType::eSkill)
		{
			_eCurItemType = EShopItemType::eAll;
			_UpdateOnItemTypeChanged();
		}

		BtnSortOut.SetVisibility(_eCurFuncType == EShopFuncType::eSaleFromDepot ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	private void _UpdateOnItemTypeChanged()
	{
		WBP_Store_BuyFrame.ShowWithEmpty();
		WBP_Store_SaleFrame.ShowWithEmpty();

		for (auto& ItemTypeUI : _ItemTypeTabs)
		{
			ItemTypeUI.SetSelectState(int(_eCurItemType) == ItemTypeUI.GetTabIndex());
		}
	}

	private void _InitFuncTabUI()
	{
		// auto BuyItemUI = Cast<UNeonTabItemLv1>(ListFuncTab.CreateEntry());
		// BuyItemUI.SetData(FNeonTabItemCfgData(NeonL10N::GetCodeText("ShopFuncType_Buy"), int32(EShopFuncType::eBuyFromShop)));
		// BuyItemUI.OnClickAtTabItem.AddUFunction(this, n"_OnClickAtShopFuncTabItem");
		// _ShopFuncTabs.Add(BuyItemUI);

		// auto SaleItemUI = Cast<UNeonTabItemLv1>(ListFuncTab.CreateEntry());
		// SaleItemUI.SetData(FNeonTabItemCfgData(NeonL10N::GetCodeText("ShopFuncType_Sale"), int32(EShopFuncType::eSaleFromDepot)));
		// SaleItemUI.OnClickAtTabItem.AddUFunction(this, n"_OnClickAtShopFuncTabItem");
		// _ShopFuncTabs.Add(SaleItemUI);

 
	}

	//刷新逻辑
	private void _InitItemTypeTabUI()
	{
		// auto AllTypeUI = Cast<UCommonTabItemLv2>(ListItemTypeTab.CreateEntry());
		// AllTypeUI.SetData(FCommonTabItemLv2CfgData(NeonL10N::GetCodeText("AllType"), int32(EShopItemType::eAll)));
		// AllTypeUI.OnClickAtTabItem.AddUFunction(this, n"_OnClickAtItemTypeTabItem");
		// AllTypeUI.SetSelectState(true);
		// _ItemTypeTabs.Add(AllTypeUI);

		// auto WeaponTypeUI = Cast<UCommonTabItemLv2>(ListItemTypeTab.CreateEntry());
		// WeaponTypeUI.SetData(FCommonTabItemLv2CfgData(NeonL10N::GetCodeText("Weapon"), int32(EShopItemType::eWeapon)));
		// WeaponTypeUI.OnClickAtTabItem.AddUFunction(this, n"_OnClickAtItemTypeTabItem");
		// _ItemTypeTabs.Add(WeaponTypeUI);

		// auto BulletTypeUI = Cast<UCommonTabItemLv2>(ListItemTypeTab.CreateEntry());
		// BulletTypeUI.SetData(FCommonTabItemLv2CfgData(NeonL10N::GetCodeText("ItemType_Bullet"), int32(EShopItemType::eBullet)));
		// BulletTypeUI.OnClickAtTabItem.AddUFunction(this, n"_OnClickAtItemTypeTabItem");
		// _ItemTypeTabs.Add(BulletTypeUI);

		// auto CureHpTypeUI = Cast<UCommonTabItemLv2>(ListItemTypeTab.CreateEntry());
		// CureHpTypeUI.SetData(FCommonTabItemLv2CfgData(NeonL10N::GetCodeText("Medical"), int32(EShopItemType::eCureHp)));
		// CureHpTypeUI.OnClickAtTabItem.AddUFunction(this, n"_OnClickAtItemTypeTabItem");
		// _ItemTypeTabs.Add(CureHpTypeUI);

		// _SkillTypeTabUI = Cast<UCommonTabItemLv2>(ListItemTypeTab.CreateEntry());
		// _SkillTypeTabUI.SetData(FCommonTabItemLv2CfgData(NeonL10N::GetCodeText("ItemType_Skill"), int32(EShopItemType::eSkill)));
		// _SkillTypeTabUI.OnClickAtTabItem.AddUFunction(this, n"_OnClickAtItemTypeTabItem");
		// _ItemTypeTabs.Add(_SkillTypeTabUI);
	}

	void _UpdateItemListDataAndUI(bool bSortShopItem = true)
	{
		// Warning(f"_UpdateItemListDataAndUI, bSort:{bSortShopItem}");
		if (_eCurFuncType == EShopFuncType::eBuyFromShop) // 购买，展示
		{
			auto ShopDataSys = UNeonClientSysMgr::Get().ShopDataSys;
			auto CurShopCfgID = ShopDataSys.DefaultShopCfgID;

			if (_eCurItemType == EShopItemType::eAll)
			{
				_AllShopItems = ShopDataSys.QueryAllItemDataInShop(CurShopCfgID);
			}
			else if (_eCurItemType == EShopItemType::eWeapon)
			{
				_AllShopItems = ShopDataSys.QueryDataByItemDetailTypeInShops(_TargetWeaponType, CurShopCfgID, false);
			}
			else if (_eCurItemType == EShopItemType::eBullet)
			{
				_AllShopItems = ShopDataSys.QueryDataByItemDetailTypeInShops(_TargetBulletType, CurShopCfgID, false);
			}
			else if (_eCurItemType == EShopItemType::eCureHp)
			{
				_AllShopItems = ShopDataSys.QueryDataByItemDetailTypeInShops(_TargetCureHpType, CurShopCfgID, false);
			}
			else if (_eCurItemType == EShopItemType::eSkill)
			{
				_AllShopItems = ShopDataSys.QueryDataByItemDetailTypeInShops(_TargetSkillType, CurShopCfgID, false);
			}
			else
			{
				Error(f"_UpdateItemListDataAndUI, 异常:暂时未受支持的ItemType:{_eCurItemType}");
			}

			_TrySortAllShopItems(bSortShopItem);

			// 更新选中状态
			if (_CurSelectDataIndex >= 0 && _CurSelectDataIndex < _AllShopItems.Num())
			{
				auto& CurSelectItemData = _AllShopItems[_CurSelectDataIndex];
				if (CurSelectItemData.GoodsCfgID == WBP_Store_BuyFrame.GetCurSelectItemGoodsID() && CurSelectItemData.MaxCanBuyCount > 0)
				{
					WBP_Store_BuyFrame.ShowWithData(CurSelectItemData);
				}
				else
				{
					_CurSelectDataIndex = -1;
					WBP_Store_BuyFrame.ShowWithEmpty();
				}
			}
			else
			{
				_CurSelectDataIndex = -1;
				WBP_Store_BuyFrame.ShowWithEmpty();
			}

			auto TotalRowCount = Math::IntegerDivisionTrunc(_AllShopItems.Num(), _ItemCountPerRow) + (_AllShopItems.Num() % _ItemCountPerRow != 0 ? 1 : 0);
			Log(f"_ShowShopItems, ItemCount:{_AllShopItems.Num()}, RowCount:{TotalRowCount}");
			ListItemContainer.SetItemCount(TotalRowCount);
		}
		else if (_eCurFuncType == EShopFuncType::eSaleFromDepot) // 售卖，展示仓库中的物品列表
		{
			auto DepotDataSys = UNeonClientSysMgr::Get().NeonDepotSys;

			if (_eCurItemType == EShopItemType::eAll)
			{
				_AllDepotItems = DepotDataSys.GetAllItems();
			}
			else if (_eCurItemType == EShopItemType::eWeapon)
			{
				_AllDepotItems = DepotDataSys.GetItemsByDetailType(_TargetWeaponType);
			}
			else if (_eCurItemType == EShopItemType::eBullet)
			{
				_AllDepotItems = DepotDataSys.GetItemsByDetailType(_TargetBulletType);
			}
			else if (_eCurItemType == EShopItemType::eCureHp)
			{
				_AllDepotItems = DepotDataSys.GetItemsByDetailType(_TargetCureHpType);
			}

			_SortAllDepotItems();

			// 更新选中状态
			if (_CurSelectDataIndex >= 0 && _CurSelectDataIndex < _AllDepotItems.Num())
			{
				auto NewSelectItemData = _AllDepotItems[_CurSelectDataIndex];
				if (NewSelectItemData.ItemInstId == WBP_Store_SaleFrame.GetCurSelectItemInstID())
				{
					WBP_Store_SaleFrame.ShowWithData(NewSelectItemData);
				}
				else
				{
					_CurSelectDataIndex = -1;
					WBP_Store_SaleFrame.ShowWithEmpty();
				}
			}
			else
			{
				_CurSelectDataIndex = -1;
				WBP_Store_SaleFrame.ShowWithEmpty();
			}

			auto TotalRowCount = Math::IntegerDivisionTrunc(_AllDepotItems.Num(), _ItemCountPerRow) + (_AllDepotItems.Num() % _ItemCountPerRow != 0 ? 1 : 0);
			Log(f"_ShopDepotItems, ItemCount:{_AllDepotItems.Num()}, RowCount:{TotalRowCount}");
			ListItemContainer.SetItemCount(TotalRowCount);
		}
		else
		{
			Error(f"_UpdateItemListDataAndUI, 异常:暂时未受支持的ShopFuncType:{_eCurFuncType}");
		}
	}

	private void _TrySortAllShopItems(bool bSort)
	{
		if (bSort || _CachedShopItemGoodsCfgIDSeq.Num() < _AllShopItems.Num())
		{
			// 2025/10/29 排序规则:保序，但是把卖光的排到后面去。
			auto TempShopItems = _AllShopItems;
			_AllShopItems = TArray<FShopItemQueryData>();
			TArray<int32> AllSoldOutItemIndex;
			for (int32 Index = 0; Index < TempShopItems.Num(); ++Index)
			{
				auto& ShopItemData = TempShopItems[Index];
				if (ShopItemData.MaxCanBuyCount > 0)
				{
					_AllShopItems.Add(ShopItemData);
				}
				else
				{
					AllSoldOutItemIndex.Add(Index);
				}
			}
			for (auto ItemIndex : AllSoldOutItemIndex)
			{
				auto& ShopItemData = TempShopItems[ItemIndex];
				_AllShopItems.Add(ShopItemData);
			}

			// 重新记录顺序
			_CachedShopItemGoodsCfgIDSeq.Empty();
			for (const auto& ShopItemData : _AllShopItems)
			{
				_CachedShopItemGoodsCfgIDSeq.Add(ShopItemData.GoodsCfgID);
			}
		}
		else
		{
			auto TempShopItems = _AllShopItems;
			TMap<int32, int32> GoodsCfgID2Index;
			for (int32 Index = 0; Index < TempShopItems.Num(); ++Index)
			{
				auto& ShopItemData = TempShopItems[Index];
				GoodsCfgID2Index.Add(ShopItemData.GoodsCfgID, Index);
			}

			_AllShopItems = TArray<FShopItemQueryData>();
			for (auto GoodsCfgID : _CachedShopItemGoodsCfgIDSeq)
			{
				int32 ItemIndex = 0;
				if (GoodsCfgID2Index.Find(GoodsCfgID, ItemIndex))
				{
					_AllShopItems.Add(TempShopItems[ItemIndex]);
				}
				else
				{
					Error(f"数据异常：_CachedShopItemGoodsCfgIDSeq中出现了非法的商品GoodsCfgID:{GoodsCfgID}");
				}
			}
		}
	}

	private void _SortAllDepotItems()
	{
		// 2025/10/31，排序规则：把不能卖的放到后面去。
		auto DepotDataSys = UNeonClientSysMgr::Get().NeonDepotSys;
		auto TempDepotItems = _AllDepotItems;
		_AllDepotItems = TArray<UItem>();
		TArray<int32> AllNotSellItemIndex;
		for(int32 index = 0; index < TempDepotItems.Num(); ++index)
		{
			auto DepotItem = TempDepotItems[index];
			auto bCanSell = DepotDataSys.CheckCanSellItem(DepotItem);
			if(bCanSell)
			{
				_AllDepotItems.Add(DepotItem);
			}
			else
			{
				AllNotSellItemIndex.Add(index);
			}
		}
		for(auto ItemIndex: AllNotSellItemIndex)
		{
			_AllDepotItems.Add(TempDepotItems[ItemIndex]);
		}
	}

	UFUNCTION()
	private void _OnClickAtShopFuncTabItem(UShopTabItemLv1 ClickedTabItem, int32 ClickIndex)
	{
		Log(f"_OnClickAtShopFuncTabItem, TabIndex:{ClickIndex}");
		auto NewFuncType = EShopFuncType(ClickIndex);
		SwitchFuncType(NewFuncType);
	}

	UFUNCTION()
	private void _OnClickAtItemTypeTabItem(UCommonTabItemLv2 TypeItem, int32 ClickIndex)
	{
		Log(f"_OnClickAtShopFuncTabItem, TabIndex:{ClickIndex}");
		auto NewItemType = EShopItemType(ClickIndex);
		SwitchItemType(NewItemType);
	}

	UFUNCTION()
	private void _UpdateShopItemByData(UWidget InShopItem, int32 InIndex)
	{

		Log(f"_UpdateShopItemByData, ItemType:{InShopItem.GetName()}, Index:{InIndex}");
		auto ShopItemListUI = Cast<UShopItemList>(InShopItem);
		check(ShopItemListUI.ItemUIList.Num() == _ItemCountPerRow);

		auto ItemStartIndex = InIndex * _ItemCountPerRow;
		auto TotalItemCount = _eCurFuncType == EShopFuncType::eBuyFromShop ? _AllShopItems.Num() : _AllDepotItems.Num();
		for (int i = 0; i < _ItemCountPerRow; i++)
		{
			auto ItemUI = ShopItemListUI.ItemUIList[i];
			auto ItemDataIndex = ItemStartIndex + i;
			if (ItemDataIndex < TotalItemCount)
			{
				ItemUI.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
				ItemUI.OnClickAtShopItem.Clear();
				ItemUI.OnClickAtShopItem.AddUFunction(this, n"_OnClickAtItem");
				ItemUI.SetSelectState(ItemDataIndex == _CurSelectDataIndex);

				if (_eCurFuncType == EShopFuncType::eBuyFromShop)
				{
					ItemUI.SetShowAsShopItem(ItemDataIndex, _AllShopItems[ItemDataIndex]);
				}
				else if (_eCurFuncType == EShopFuncType::eSaleFromDepot)
				{
					ItemUI.SetShowAsDepotItemToSale(ItemDataIndex, _AllDepotItems[ItemDataIndex]);
				}

				// 根据item在列表中的左，中，右位置显示不同的样式
				int32 DecoTag = i == 0 ? -1 : (i + 1 == _ItemCountPerRow ? 1 : 0);
				ItemUI.SetDecorateTag(DecoTag);
			}
			else
			{
				ItemUI.SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}

	UFUNCTION()
	private void _OnClickAtItem(UNeonShopItemWidget ItemUI, int32 DataIndex, EShopItemUIDataType eItemUIDataType)
	{
		if (eItemUIDataType == EShopItemUIDataType::eBuyFromShop && _eCurFuncType == EShopFuncType::eBuyFromShop)
		{
			if (DataIndex < _AllShopItems.Num())
			{
				auto& ShopItemData = _AllShopItems[DataIndex];
				if (ShopItemData.MaxCanBuyCount == 0)
				{
					ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_ShopItemNumNotEnough"));
					return; // 点到没有库存的物品时，不切换选中状态。
				}

				_CurSelectDataIndex = DataIndex;
				WBP_Store_BuyFrame.ShowWithData(ShopItemData);

				_UpdateItemListDataAndUI(false); // 更新选中状态.
			}
		}
		else if (eItemUIDataType == EShopItemUIDataType::eSaleFromDepot && _eCurFuncType == EShopFuncType::eSaleFromDepot)
		{
			if (DataIndex >= 0 && DataIndex < _AllDepotItems.Num())
			{
				auto DepotItem = _AllDepotItems[DataIndex];
				auto DepotDataSys = UNeonClientSysMgr::Get().NeonDepotSys;
				if (!DepotDataSys.CheckCanSellItem(DepotItem))
				{
					ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("Mesg_DepotItemCannotSell"));
					// return;
				}

				_CurSelectDataIndex = DataIndex;
				WBP_Store_SaleFrame.ShowWithData(DepotItem);

				_UpdateItemListDataAndUI(); // 更新选中状态
			}
		}
	}
}