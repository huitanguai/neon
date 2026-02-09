USTRUCT()
struct FDepotTypeData
{
	TArray<UItem> ItemDataArr;
}

class UDepotMain : UWndBase
{
	private UDynamicEntryBox ListTab;
	private ULoopScrollGrid LoopScrollGrid;
	private UButton BtnSortOut;
	private UImage ImgIconValueHover; // 货币数量
	private UCommonTextBlock TxtValueHover;
	private UButton BtnBack;
	private UWidgetAnimation AnimStart;

	private UButton BtnBulkSales;
	private UButton BtnCancelSale;
	private UCanvasPanel FrameBulkSales;
	private UCanvasPanel SelectStateCanvas;
	private UNButton SelectBatchBtn;
	private UTextBlock TxtSellQuantity;
	private UButton BtnSellItems;
	private UButton BtnSellingBulk;
	private UWidgetAnimation AnimSellTipsStart;
	private UWidgetAnimation AnimSellTipsOut;
	private UCommonActivatableWidgetSwitcher BtnSellBatchSelectSwitcher;

	UNeonDepotDataSubsystem DepotDataMgr;

	TArray<UCommonTabItemLv2> TabItemWidgetArr;

	const int32 GridItemNumPerRow = 7; // ui上每行显示7个item。
	private EDepotItemType CurSelectItemType = EDepotItemType::AllType;
	int32 SelectTabIndex = -1;
	const int32 DefaultTabIndex = 0;

	private EDepotViewState CurViewState = EDepotViewState::NormalView;
	private TArray<int> CouldSellItemsPos; // 当前背包里可以出售的物品
	private int32 CurTotalSellingPrice = 0;
	private float LastBtnSellTimeStamp = 0.0f;
	private UCommonItemListPopup SellItemListPopup;
	private int CurSingleSellItemPos = -1;
	private TMap<EDepotItemType, EDepotSellSelectState> SellSelectStateMap;
	private TArray<int32> SellSelectItemList;

	TMap<int, FDepotTypeData> ItemDataArrMap;

	private TSet<EItemDetailType> _TargetWeaponType; // 武器
	private TSet<EItemDetailType> _TargetBulletType; // 子弹
	private TSet<EItemDetailType> _TargetCureHpType; // 医疗
	private TSet<EItemDetailType> _TargetLootType;	 // 战利品

	FGameplayMessageListenerHandle EventSelectItemHandle;
	FGameplayMessageListenerHandle EventSelectSubItemHandle;

	UFUNCTION(BlueprintOverride)
	private void OnCreated()
	{
		ListTab = Cast<UDynamicEntryBox>(UMGWidget.FindChildWidget(n"ListTab"));
		LoopScrollGrid = Cast<ULoopScrollGrid>(UMGWidget.FindChildWidget(n"LoopScrollGrid"));
		BtnSortOut = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnSortOut"));
		ImgIconValueHover = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgIconValueHover"));
		TxtValueHover = Cast<UCommonTextBlock>(UMGWidget.FindChildWidget(n"TxtValueHover"));
		BtnBack = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnBack"));
		BtnBulkSales = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnSortSell"));
		FrameBulkSales = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"FrameSell"));
		BtnCancelSale = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnCancelSale"));
		SelectStateCanvas = Cast<UCanvasPanel>(UMGWidget.FindChildWidget(n"SelectStateCanvas"));
		SelectBatchBtn = Cast<UNButton>(UMGWidget.FindChildWidget(n"BtnSelectBatch"));
		TxtSellQuantity = Cast<UTextBlock>(UMGWidget.FindChildWidget(n"TxtQuantity"));
		BtnSellItems = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnTipsSell"));
		BtnSellingBulk = Cast<UButton>(UMGWidget.FindChildWidget(n"BtnSellingBulk"));
		BtnSellBatchSelectSwitcher = Cast<UCommonActivatableWidgetSwitcher>((UMGWidget.FindChildWidget(n"BtnSellBatchSelectSwitcher")));
		AnimSellTipsStart = UMGWidget.GetAnimationByName(n"AnimSellTipsStart");
		AnimSellTipsOut = UMGWidget.GetAnimationByName(n"AnimSellTipsOut");

		UMGWidget.bIsFocusable = false;
		RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);
		RegisterUIInputActionByTag(GameplayTags::UI_Action_BatchSale);
	}

	UFUNCTION(BlueprintOverride)
	private void OnShow()
	{
		DepotDataMgr = UNeonClientSysMgr::Get().NeonDepotSys;
		RegitsterEvent();
		InitData();
		InitUI();

		DepotDataMgr.RequestSortInventoryList(); // 每次进入重排一次序
	}

	UFUNCTION(BlueprintOverride)
	void OnHide()
	{
		Log("UDepotMain OnHide");
		UnRegisterEvent();
		ClearData();
	}

	UFUNCTION(BlueprintOverride)
	private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
	{
		if (InputTag == GameplayTags::UI_Action_Escape)
		{
			Log("DepotMain OnKeyDown, Escape");
			OnBtnBackClick();
		}

		else if (InputTag == GameplayTags::UI_Action_BatchSale)
		{
			Log("DepotMain OnKeyDown, F");
			if (CurViewState == EDepotViewState::NormalView)
			{
				OnBtnBulkSalesClick();
			}
			else
			{
				OnBtnSellItemsClick();
			}
		}
	}

	void RegitsterEvent()
	{
		BtnSortOut.OnClicked.AddUFunction(this, n"OnBtnSortClick");
		BtnSortOut.OnHovered.AddUFunction(this, n"OnBtnSortHovered");
		BtnSortOut.OnUnhovered.AddUFunction(this, n"OnBtnSortUnHovered");
		BtnBack.OnClicked.AddUFunction(this, n"OnBtnBackClick");
		DepotDataMgr.InventoryListEvent.AddUFunction(this, n"OnGetInventoryListData");
		DepotDataMgr.InventoryChangeEvent.AddUFunction(this, n"OnGetInventoryListData");
		DepotDataMgr.BatchSellItemEvent.AddUFunction(this, n"OnBatchSellItemEvent");
		LoopScrollGrid.OnRefreshItemByStep.AddUFunction(this, FName("UpdateInventoryItem"));
		ViewUtil::BindBtnClick(BtnBulkSales, this, n"OnBtnBulkSalesClick");
		ViewUtil::BindBtnHovered(BtnBulkSales, this, n"OnBtnBulkSalesHovered");
		ViewUtil::BindBtnUnhovered(BtnBulkSales, this, n"OnBtnBulkSalesUnHovered");
		ViewUtil::BindBtnClick(BtnCancelSale, this, n"OnBtnCancelSaleClick");
		ViewUtil::BindBtnClick(BtnSellItems, this, n"OnBtnSellItemsClick");
		ViewUtil::BindBtnClick(BtnSellingBulk, this, n"OnBtnBulkSalesClick");
		SelectBatchBtn.SetOnClickExt(FOnNClickEvent(this, n"OnSaleCheckStateChange"), 0);
		LoopScrollGrid.bDelayLoad = false;

		LoopScrollGrid.Padding.Y = 0;
		Log(f"UDepotMain LoopScrollGrid ItemType:{LoopScrollGrid.ItemType}}");

		UNeonClientSysMgr::Get().UIDataObserveSys.AddListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this, n"_OnMoneyDataChange");
	}

	void UnRegisterEvent()
	{
		BtnSortOut.OnClicked.Unbind(this, n"OnBtnSortClick");
		BtnSortOut.OnClicked.Unbind(this, n"OnBtnSortHovered");
		BtnSortOut.OnClicked.Unbind(this, n"OnBtnSortUnHovered");
		BtnBack.OnClicked.Unbind(this, n"OnBtnBackClick");
		DepotDataMgr.InventoryListEvent.Unbind(this, n"OnGetInventoryListData");
		DepotDataMgr.InventoryChangeEvent.Unbind(this, n"OnGetInventoryListData");
		DepotDataMgr.BatchSellItemEvent.AddUFunction(this, n"OnBatchSellItemEvent");
		LoopScrollGrid.OnRefreshItemByStep.Unbind(this, n"UpdateInventoryItem");
		ViewUtil::UnbindBtnClick(BtnBulkSales, this, n"OnBtnBulkSalesClick");
		ViewUtil::UnbindBtnHovered(BtnBulkSales, this, n"OnBtnBulkSalesHovered");
		ViewUtil::UnbindBtnUnhovered(BtnBulkSales, this, n"OnBtnBulkSalesUnHovered");
		ViewUtil::UnbindBtnClick(BtnCancelSale, this, n"OnBtnCancelSaleClick");
		ViewUtil::UnbindBtnClick(BtnSellItems, this, n"OnBtnSellItemsClick");
		ViewUtil::UnbindBtnClick(BtnSellingBulk, this, n"OnBtnBulkSalesClick");

		UNeonClientSysMgr::Get().UIDataObserveSys.RemoveListenerWithDataType(EUIDataEventType::eMainPlayerMoneyChanged, this);
	}

	void InitData()
	{
		_TargetWeaponType.Add(EItemDetailType::Small_Weapon);
		_TargetWeaponType.Add(EItemDetailType::Heavy_Weapon);
		_TargetWeaponType.Add(EItemDetailType::Throwable_Weapon);

		_TargetBulletType.Add(EItemDetailType::Small_Weapon_Bullet);
		_TargetBulletType.Add(EItemDetailType::Heavy_Weapon_Bullet);

		_TargetCureHpType.Add(EItemDetailType::Basic_CureHp);

		_TargetLootType.Add(EItemDetailType::Basic_Supply);

		UItemContainer DepotItemContainer = DepotDataMgr.GetClientItemContainer();
		InitDepotItemList(DepotItemContainer);

		SellSelectStateMap.Add(EDepotItemType::AllType, EDepotSellSelectState::None);
		SellSelectStateMap.Add(EDepotItemType::Weapon, EDepotSellSelectState::None);
		SellSelectStateMap.Add(EDepotItemType::Bullet, EDepotSellSelectState::None);
		SellSelectStateMap.Add(EDepotItemType::CureHp, EDepotSellSelectState::None);
		SellSelectStateMap.Add(EDepotItemType::Loot, EDepotSellSelectState::None);
	}

	void ClearData()
	{
		TArray<UUserWidget> UserWidgetArr = ListTab.GetAllEntries();
		for (auto Item : UserWidgetArr)
		{
			ListTab.RemoveEntry(Item);
			ListTab.Reset();
		}

		for (auto Item : TabItemWidgetArr)
		{
			Item.RemoveFromParent();
		}
		TabItemWidgetArr.Empty();

		// 列表
		LoopScrollGrid.SetItemCount(0);
		ItemDataArrMap.Empty();

		CouldSellItemsPos.Empty();
		CurSingleSellItemPos = -1;
		SellSelectItemList.Empty();

		SetSelectTabIndex(-1);
	}

	void InitUI()
	{
		auto UIResID = ClientGameUitls::GetMoneyIconResID(EMoneyType::Common);
		WidgetFunc::SetImageBrushByUIResID(ImgIconValueHover, UIResID, true);
		SetFrameBulkSalesVisible(false, false);

		CreateTabList();

		InitGrid();
	}

	// 初始化格子数
	void InitGrid()
	{
		int32 GridNum = DepotDataMgr.GetDepotCapacity();
		LoopScrollGrid.SetItemCount(GridNum);
	}

	UFUNCTION()
	void OnGetInventoryListData(UItemContainer Container)
	{
		InitDepotItemList(Container);
	}

	void InitDepotItemList(UItemContainer Container)
	{
		ResetDepotData();
		Log(f"GetInventoryListData Container Num:{Container.ItemList.Num()}");
		if (Container == nullptr || Container.ItemList.IsEmpty())
		{
			DepotDataMgr.RequestInitDepotItemList();
			return;
		}

		// 全部
		int TabType = int(EDepotItemType::AllType);
		if (ItemDataArrMap.Contains(TabType))
		{
			ItemDataArrMap[TabType].ItemDataArr = DepotDataMgr.GetAllItems();
		}

		// 武器
		InsertDepotData(EDepotItemType::Weapon, _TargetWeaponType);
		// 子弹
		InsertDepotData(EDepotItemType::Bullet, _TargetBulletType);
		// 药品
		InsertDepotData(EDepotItemType::CureHp, _TargetCureHpType);
		// 战利品
		InsertDepotData(EDepotItemType::Loot, _TargetLootType);

		InitGrid();
	}

	void ResetDepotData()
	{
		ItemDataArrMap.Empty();
		TArray<FCommonTabItemLv2CfgData> TabDataArr = DepotDataMgr.GetDepotTabData();
		for (auto TabData : TabDataArr)
		{
			FDepotTypeData DepotTypeData = FDepotTypeData();
			DepotTypeData.ItemDataArr.Empty();
			ItemDataArrMap.Add(TabData.Index, DepotTypeData);
		}

		CouldSellItemsPos.Reset();
		SellSelectItemList.Reset();
		AddSellItemPrice(-CurTotalSellingPrice);
		CurSingleSellItemPos = -1;
		if(CurViewState == EDepotViewState::BulkSalesView)
		{
			UpdateBatchSellSelectState();
		}
	}

	void InsertDepotData(EDepotItemType ItemType, TSet<EItemDetailType> TargetDetailTypes)
	{
		int TabType = int(ItemType);
		if (ItemDataArrMap.Contains(TabType))
		{
			ItemDataArrMap[TabType].ItemDataArr = DepotDataMgr.GetItemsByDetailType(TargetDetailTypes);
		}
	}

	UFUNCTION()
	private void _OnMoneyDataChange(int32 IntMoneyType, int32 MoneyCount)
	{
		auto eMoneyType = EMoneyType(IntMoneyType);
		if (eMoneyType == EMoneyType::Common)
		{
			TxtValueHover.SetText(FText::AsNumber(MoneyCount, FNumberFormattingOptions()));
		}
	}

	UFUNCTION()
	void UpdateInventoryItem(UWidget InItem, int32 InIndex)
	{
		int TmpIndex = SelectTabIndex;
		if (SelectTabIndex < 0 || SelectTabIndex > ItemDataArrMap.Num() - 1)
		{
			TmpIndex = DefaultTabIndex;
			SetSelectTabIndex(0);
		}

		if (ItemDataArrMap.IsEmpty())
			return;
		UItemWidget ItemWidget = Cast<UItemWidget>(InItem);
		if (ItemWidget != nullptr)
		{
			UItem Item = NewObject(this, UItem);
			if (ItemDataArrMap.Contains(TmpIndex) && ItemDataArrMap[TmpIndex].ItemDataArr.IsValidIndex(InIndex))
			{
				Item = ItemDataArrMap[TmpIndex].ItemDataArr[InIndex];
			}

			ItemWidget.SetData(Item);
			ItemWidget.OnItemSelectEvent.UnbindObject(this);
			ItemWidget.OnItemSelectEvent.AddUFunction(this, n"OnItemSelectEvent");
			if (CurViewState == EDepotViewState::BulkSalesView)
			{
				UpdateSellViewItemState(ItemWidget);
			}
			else
			{
				if (ItemWidget.CurrentItemData.ItemPos == CurSingleSellItemPos)
				{
					ItemWidget.SetItemSelectSellVisible(true);
					ItemWidget.SetShowSellPrice(true);
				}
			}

			// 根据item在列表中的左，中，右位置显示不同的样式
			int32 DecoTag = InIndex % GridItemNumPerRow == 0 ? -1 : ((InIndex + 1) % GridItemNumPerRow == 0 ? 1 : 0);
			ItemWidget.SetDecorateTag(DecoTag);
		}
	}

	void UpdateSellViewItemState(UItemWidget ItemWidget)
	{
		if (!ItemWidget.IsValid_())
			return;

		UItem Item = ItemWidget.CurrentItemData;
		ItemWidget.SetItemNotSaleVisible(!DepotDataMgr.CheckCanSellItem(Item));

		if (SellSelectItemList.Contains(Item.ItemPos))
		{
			ItemWidget.SetItemSelectSellVisible(true);
		}
		TArray<int> AllSellItems = GetCouldSellItems();
		if (AllSellItems.Contains(ItemWidget.CurrentItemData.ItemPos))
		{
			ItemWidget.SetShowSellPrice(true);
		}
		FString NumStr = FString::Format("{0}", Item.GetItemSellPrice() * Item.GetItemNum());
		ItemWidget.TxtItemNum.SetText(FText::FromString(NumStr));
	}

	private void UpdateAllSellBatchListByPos(const bool bIsAdd, int32 ItemPos)
	{
		int ItemPrice = GetItemSellPrice(ItemPos);
		if (bIsAdd)
		{
			if (!SellSelectItemList.Contains(ItemPos))
			{
				SellSelectItemList.Add(ItemPos);
				AddSellItemPrice(ItemPrice);
			}
		}
		else
		{
			int32 SelectedSellIndex = SellSelectItemList.FindIndex(ItemPos);
			if (SelectedSellIndex != -1)
			{
				SellSelectItemList.RemoveAtSwap(SelectedSellIndex);
				AddSellItemPrice(-ItemPrice);
			}
		}
		SetSellItemSelectVisible(ItemPos, bIsAdd);
	}

	private void UpdateBatchSellSelectState()
	{
		EDepotSellSelectState CurrentState = EDepotSellSelectState::None;
		if (SellSelectItemList.Num() > 0)
		{
			FDepotTypeData DepotTypeData;
			if (ItemDataArrMap.Find(int(CurSelectItemType), DepotTypeData))
			{
				if (DepotTypeData.ItemDataArr.Num() > 0)
				{
					CurrentState = EDepotSellSelectState::All;
					for (auto& Item : DepotTypeData.ItemDataArr)
					{
						if (DepotDataMgr.CheckCanSellItem(Item) && !SellSelectItemList.Contains(Item.ItemPos))
						{
							CurrentState = EDepotSellSelectState::Part;
							break;
						}
					}
				}
			}
		}
		ChangeSellSelectState(CurrentState);
	}

	private void UpdateAllSellBatchListByType(const bool bIsAdd)
	{
		FDepotTypeData DepotTypeData;
		if (ItemDataArrMap.Find(int(CurSelectItemType), DepotTypeData))
		{
			for (auto& Item : DepotTypeData.ItemDataArr)
			{
				if (DepotDataMgr.CheckCanSellItem(Item))
				{
					UpdateAllSellBatchListByPos(bIsAdd, Item.ItemPos);
				}
			}
		}
	}

	// #region 事件

	UFUNCTION()
	void OnBtnSortClick()
	{
		Log("UDepotMain OnBtnSortClick");
		DepotDataMgr.RequestSortInventoryList();

		// //TODO 测试数据，当前选中售卖的物品数据
		// //全部
		// int AllTabType = int(EDepotItemType::AllType);
		// if (ItemDataArrMap.Contains(AllTabType))
		// {

		// }

		// //子弹
		// int BulletTabType = int(EDepotItemType::Bullet);
		// if (ItemDataArrMap.Contains(BulletTabType))
		// {

		// }

		// //药品
		// int CurHpTabType = int(EDepotItemType::CureHp);
		// if (ItemDataArrMap.Contains(CurHpTabType))
		// {

		// }

		// //else 自定义数据
		// DepotDataMgr.RequestBatchSellItem(ItemDataArrMap[AllTabType].ItemDataArr);
	}

	UFUNCTION()
	void OnBtnSortHovered()
	{
		FCommonHoverTipData TipData;
		TipData.TxtContent = NeonL10N::GetCodeText("AutoSortDepot");
		ClientGameUitls::ShowCommonHoverTips(TipData);
	}

	UFUNCTION()
	void OnBtnSortUnHovered()
	{
		Log("UDepotMain OnBtnSortUnHovered");
		ClientGameUitls::HideCommonHoverTips();
	}

	UFUNCTION()
	void OnBtnBackClick()
	{
		if (CurViewState == EDepotViewState::BulkSalesView || CurViewState == EDepotViewState::SingleSellView)
		{
			OnBtnCancelSaleClick();
			return;
		}
		UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
		Hide();
		ViewUtil::ShowWnd(GameMainWndName::GameStartLobby);
	}

	UFUNCTION()
	void OnClickedTabItemHandle(UCommonTabItemLv2 Item, int32 Index)
	{
		Log(f"UDepotMain OnClickedTabItemHandle Index:{Index}");
		SetSelectTabIndex(Index);

		TArray<UUserWidget> UserWidgetArr = ListTab.GetAllEntries();
		for (auto Tmp : UserWidgetArr)
		{
			UCommonTabItemLv2 TmpItem = Cast<UCommonTabItemLv2>(Tmp);
			TmpItem.SetSelectState(TmpItem.GetTabIndex() == SelectTabIndex);
		}

		InitGrid();
		UpdateBatchSellSelectState();
	}

	UFUNCTION()
	void OnBtnBulkSalesClick()
	{
		Log("UDepotMain OnBtnBulkSalesClick");
		SwitchViewState(EDepotViewState::BulkSalesView);
	}

	UFUNCTION()
	void OnBtnBulkSalesHovered()
	{
		ViewUtil::ShowCommonHoverTips("Depot_Btn_Bulksale");
	}

	UFUNCTION()
	void OnBtnBulkSalesUnHovered()
	{
		Log("UDepotMain OnBtnBulkSalesUnHovered");
		ViewUtil::HideCommonHoverTips();
	}

	UFUNCTION()
	void OnBtnCancelSaleClick()
	{
		Log("UDepotMain OnBtnCancelSaleClick");
		CurSingleSellItemPos = -1;
		SwitchViewState(EDepotViewState::NormalView);
	}

	UFUNCTION()
	void OnBtnSellItemsClick()
	{
		if (CurViewState == EDepotViewState::SingleSellView)
		{
			OnSingleSellItem();
			return;
		}
		auto NowTime = ClientTimeUtils::GetCurServerWorldTime();
		if (NowTime - LastBtnSellTimeStamp < 0.2f)
		{
			ClientGameUitls::ShowCommonTips(NeonL10N::GetCodeText("ClickFrequently"));
			return;
		}
		LastBtnSellTimeStamp = NowTime;

		ShowItemListPopup();
	}

	UFUNCTION()
	void OnBatchSellItemEvent(UInventoryItemInfoObject ItemInfoObj)
	{
		// 物品出售后，数据更新已经在别的协议中处理过，此处只负责显示tips。
		if (CurViewState == EDepotViewState::SingleSellView)
		{
			SwitchViewState(EDepotViewState::NormalView);
		}
		auto RawText = NeonL10N::GetCodeText("Common_Get_Item");
		auto ItemName = DTConfigUtil::GetItemCfgByID(ItemInfoObj.GetItemCfgID()).Name;
		ClientGameUitls::ShowCommonTips(FText::Format(RawText, ItemName, ItemInfoObj.GetItemNum()));
	}

	UFUNCTION()
	void OnSaleCheckStateChange(int Param)
	{
		EDepotSellSelectState CurrentType;
		if (!SellSelectStateMap.Find(CurSelectItemType, CurrentType))
		{
			return;
		}

		if (CurrentType == EDepotSellSelectState::Part)
		{
			UpdateAllSellBatchListByType(true);
			CurrentType = EDepotSellSelectState::All;
			SellSelectStateMap[CurSelectItemType] = EDepotSellSelectState::All;
		}
		else if (CurrentType == EDepotSellSelectState::All)
		{
			UpdateAllSellBatchListByType(false);
			SellSelectStateMap[CurSelectItemType] = EDepotSellSelectState::None;
		}
		else
		{
			UpdateAllSellBatchListByType(true);
			SellSelectStateMap[CurSelectItemType] = EDepotSellSelectState::All;
		}

		UpdateBatchSellSelectState();
	}

	private void ChangeSellSelectState(EDepotSellSelectState NewState)
	{
		switch (NewState)
		{
			case EDepotSellSelectState::None:
				BtnSellBatchSelectSwitcher.SetActiveWidgetIndex(0);
				break;
			case EDepotSellSelectState::Part:
				BtnSellBatchSelectSwitcher.SetActiveWidgetIndex(1);
				break;
			case EDepotSellSelectState::All:
				BtnSellBatchSelectSwitcher.SetActiveWidgetIndex(2);
				break;
		}
		if(SellSelectStateMap.Contains(CurSelectItemType))
		{
			SellSelectStateMap[CurSelectItemType] = NewState;
		}
	}

	UItemWidget GetItemWidgetByItemPos(const int ItemPos)
	{
		UCanvasPanel ItemRoot = LoopScrollGrid.GetCanvasPanel();
		if (IsValid(ItemRoot))
		{
			for (auto Widget : ItemRoot.GetAllChildren())
			{
				UItemWidget Item = Cast<UItemWidget>(Widget);
				if (Item != nullptr && Item.CurrentItemData.ItemPos == ItemPos)
				{
					return Item;
				}
			}
		}
		return nullptr;
	}

	void SetSellItemSelectVisible(const int ItemIndex, const bool bIsShow)
	{
		UItemWidget Item = GetItemWidgetByItemPos(ItemIndex);
		if (Item != nullptr)
		{
			Item.SetItemSelectSellVisible(bIsShow);
			Item.SetShowSellPrice(bIsShow);
		}
	}

	UFUNCTION()
	void OnItemSelectEvent(UItemWidget ItemWidget, int32 Index)
	{
		if (!DepotDataMgr.CheckCanSellItem(ItemWidget.CurrentItemData))
			return;

		if (GetCouldSellItems().Contains(ItemWidget.CurrentItemData.ItemPos))
		{
			if (CurViewState == EDepotViewState::NormalView || CurViewState == EDepotViewState::SingleSellView)
			{
				SingleSellViewItemClick(ItemWidget);
			}
			else
			{
				BulkSalesViewItemClick(ItemWidget);
			}
		}
	}

	void SingleSellViewItemClick(UItemWidget ItemWidget)
	{
		bool bIsShowHigh = false;
		int ItemPos = ItemWidget.CurrentItemData.ItemPos;

		SetSellItemSelectVisible(CurSingleSellItemPos, false);
		if (CurSingleSellItemPos == ItemPos)
		{
			CurSingleSellItemPos = -1;
			if (CurViewState == EDepotViewState::SingleSellView)
			{
				SwitchViewState(EDepotViewState::NormalView);
			}
		}
		else
		{
			bIsShowHigh = true;
			CurSingleSellItemPos = ItemPos;
			if (CurViewState == EDepotViewState::NormalView)
			{
				SwitchViewState(EDepotViewState::SingleSellView);
			}
			FString NumStr = FString::Format("{0}", GetItemSellPrice(ItemPos));
			TxtSellQuantity.SetText(FText::FromString(NumStr));
		}
		ItemWidget.SetItemSelectSellVisible(bIsShowHigh);
		ItemWidget.SetShowSellPrice(bIsShowHigh);
	}

	void BulkSalesViewItemClick(UItemWidget ItemWidget)
	{
		bool bIsAdd = false;
		int ItemPos = ItemWidget.CurrentItemData.ItemPos;
		int32 SelectedSellIndex = SellSelectItemList.FindIndex(ItemPos);
		if (SelectedSellIndex != -1)
		{
			bIsAdd = false;
			UpdateAllSellBatchListByPos(false, ItemPos);
		}
		else
		{
			bIsAdd = true;
			UpdateAllSellBatchListByPos(true, ItemPos);
		}
		UpdateBatchSellSelectState();
		ItemWidget.SetItemSelectSellVisible(bIsAdd);
	}

	// #endregion

	void CreateTabList()
	{
		TArray<FCommonTabItemLv2CfgData> TabDataArr = DepotDataMgr.GetDepotTabData();
		for (auto TabData : TabDataArr)
		{
			UUserWidget TmpItem = ListTab.CreateEntry();
			UCommonTabItemLv2 Item = Cast<UCommonTabItemLv2>(TmpItem);
			Item.SetData(TabData);
			Item.OnClickAtTabItem.AddUFunction(this, n"OnClickedTabItemHandle");
			TabItemWidgetArr.Add(Item);
		}

		for (auto ItemWidget : TabItemWidgetArr)
		{
			ItemWidget.SetSelectState(ItemWidget.GetTabIndex() == DefaultTabIndex);
		}
	}

	void SetSelectTabIndex(int32 InIndex)
	{
		SelectTabIndex = InIndex;
		if (InIndex >= int(EDepotItemType::AllType) && InIndex <= int(EDepotItemType::Loot))
		{
			CurSelectItemType = EDepotItemType(InIndex);
		}
	}

	void SwitchViewState(EDepotViewState InViewState)
	{
		if (CurViewState != InViewState)
		{
			CurViewState = InViewState;
			CouldSellItemsPos.Reset();
			SellSelectItemList.Reset();
			UpdateBatchSellSelectState();
			AddSellItemPrice(-CurTotalSellingPrice);
			ViewUtil::SetActive(BtnSellingBulk, CurViewState == EDepotViewState::NormalView, true);
			if (InViewState != EDepotViewState::SingleSellView)
			{
				InitGrid();
			}
		}

		RefreshSellView();
	}

	void RefreshSellView()
	{
		const bool bIsBulkSell = CurViewState == EDepotViewState::BulkSalesView;
		const bool bIsSingleSell = CurViewState == EDepotViewState::SingleSellView;
		SetFrameBulkSalesVisible(bIsBulkSell || bIsSingleSell, bIsSingleSell);
	}

	void SetFrameBulkSalesVisible(bool IsBulkSell, bool IsSingleSell)
	{
		ViewUtil::SetActive(FrameBulkSales, IsBulkSell);
		ViewUtil::SetActive(SelectStateCanvas, !IsSingleSell);
		if (IsBulkSell)
		{
			UMGWidget.PlayAnimation(AnimSellTipsStart, 0);
		}
		else
		{
			UMGWidget.PlayAnimation(AnimSellTipsStart, 0);
		}
	}

	TArray<int> GetCouldSellItems()
	{
		if (!CouldSellItemsPos.IsEmpty())
			return CouldSellItemsPos;

		UItemContainer DepotItemContainer = DepotDataMgr.GetClientItemContainer();
		if (!DepotItemContainer.ItemList.IsEmpty())
		{
			for (auto& ItemRef : DepotItemContainer.ItemList)
			{
				if (DepotDataMgr.CheckCanSellItem(ItemRef.Get()))
				{
					CouldSellItemsPos.Add(ItemRef.Get().ItemPos);
				}
			}
		}
		return CouldSellItemsPos;
	}

	int GetItemSellPrice(int ItemIndex)
	{
		int Price = 0;
		UItemContainer DepotItemContainer = DepotDataMgr.GetClientItemContainer();
		if (!DepotItemContainer.ItemList.IsEmpty())
		{
			for (auto Item : DepotItemContainer.ItemList)
			{
				if (Item.Get().ItemPos == ItemIndex)
				{
					Price = Item.Get().GetItemSellPrice() * Item.Get().GetItemNum();
					break;
				}
			}
		}
		return Price;
	}

	void AddSellItemPrice(int32 ItemSellPrice)
	{
		CurTotalSellingPrice += ItemSellPrice;
		FString NumStr = FString::Format("{0}", CurTotalSellingPrice);
		TxtSellQuantity.SetText(FText::FromString(NumStr));
	}

	void ShowItemListPopup()
	{
		if (SellSelectItemList.Num() > 0)
		{
			ViewUtil::ShowCommonPopupItemList(GetShowPopupItemListData());
		}
	}

	TArray<FCommonPopupItemData> GetPopupSellItemList()
	{
		TArray<FCommonPopupItemData> ItemList;
		UItemContainer DepotItemContainer = DepotDataMgr.GetClientItemContainer();
		if (DepotItemContainer.ItemList.IsEmpty())
			return ItemList;

		for (auto Item : DepotItemContainer.ItemList)
		{
			if (SellSelectItemList.Contains(Item.Get().ItemPos))
			{
				int32 ItemCount = Item.Get().GetItemNum();
				int32 ItemPrice = Item.Get().GetItemSellPrice() * Item.Get().GetItemNum();
				FCommonPopupItemData ItemData;
				ItemData.Value1 = Item.Get().GetItemName();										// 名称
				ItemData.Value2 = FText::FromString("X" + String::Conv_IntToString(ItemCount)); // 数量
				ItemData.Value3 = FText::FromString(String::Conv_IntToString(ItemPrice));
				ItemList.Add(ItemData);
			}
		}

		return ItemList;
	}

	UFUNCTION()
	FShowCommonPopupItemListData GetShowPopupItemListData()
	{
		FCommonPopupItemListPopupCfg TitleData;
		TitleData.Title01 = NeonL10N::GetCodeText("Batch_Sell_Item");
		TitleData.Title03_1 = FText::FromString(String::Conv_IntToString(CurTotalSellingPrice));
		TitleData.TxtCancel = NeonL10N::GetCodeText("Cancel_Operation");
		TitleData.TxtConfirm = NeonL10N::GetCodeText("Confirm_Sell");

		FFShowCommonPopupItemListEventData OnEnterData;
		OnEnterData.Obj = this;
		OnEnterData.FuncName = n"OnItemListPopupEnterHandle";
		FFShowCommonPopupItemListEventData OnCancelData;
		OnCancelData.Obj = this;
		OnCancelData.FuncName = n"OnItemListPopupCancelHandle";

		FShowCommonPopupItemListData ShowData;
		ShowData.TitleData = TitleData;
		ShowData.ItemList = GetPopupSellItemList();
		ShowData.OnEnter = OnEnterData;
		ShowData.OnCancel = OnCancelData;
		return ShowData;
	}

	UFUNCTION()
	void OnItemListPopupEnterHandle()
	{
		Log("OnItemListPopupEnterHandle");
		DepotDataMgr.RequestBatchSellItem(SellSelectItemList);
		ViewUtil::HideWnd(GameMainWndName::CommonPopupItemList);
	}

	UFUNCTION()
	void OnItemListPopupCancelHandle()
	{
		Log("OnItemListPopupCancelHandle");
		ViewUtil::HideWnd(GameMainWndName::CommonPopupItemList);
	}

	void OnSingleSellItem()
	{
		// 快捷出售 无需二次确认
		if (CurSingleSellItemPos > -1)
		{
			TArray<int> SellItems;
			SellItems.Add(CurSingleSellItemPos);
			SetSellItemSelectVisible(CurSingleSellItemPos, false);
			CurSingleSellItemPos = -1;
			DepotDataMgr.RequestBatchSellItem(SellItems);
		}
	}
}