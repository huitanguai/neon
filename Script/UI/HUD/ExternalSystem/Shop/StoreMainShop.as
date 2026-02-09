
enum EShopTabType
{
	Merchant UMETA(DisplayName = "Merchant"), // 商人
	Task UMETA(DisplayName = "Task"),		  // 任务
}

// 商城UI主界面
class UStoreMainShop : UWndBase
{
	UPROPERTY()
	private ULoopAutoSizeScrollBox ListMerchantTab;

	UPROPERTY()
	private UCommonBackBtn BtnBack;

	UPROPERTY()
	private UDynamicEntryBox ListModelTab;

	UPROPERTY()
	private UImage ImgNPC;

	UPROPERTY()
	private UShopMain WBP_Store_Main;

	private UCommonActivatableWidgetSwitcher SwitcherModel;

	private TArray<UCommonTabItemLv2> _ItemTypeTabs;

	private TArray<FNPCConfigurationData> NPCDataList; // NPC数据表

	private int32 CurrentId = -1;

	private EShopTabType CurrentTabType = EShopTabType::Merchant;
	private TMap<EShopTabType, UWndBase> ShopTabWndMap;
	private UTaskSystemWnd TS_Wnd;

	UFUNCTION(BlueprintOverride)
	private void OnCreated()
	{
		ListMerchantTab = Cast<ULoopAutoSizeScrollBox>(UMGWidget.FindChildWidget(n"ListMerchantTab"));
		BtnBack = Cast<UCommonBackBtn>(UMGWidget.FindChildWidget(n"BtnBack"));
		BtnBack.SetIsEnabled(true);
		ListModelTab = Cast<UDynamicEntryBox>(UMGWidget.FindChildWidget(n"ListModelTab"));
		ImgNPC = Cast<UImage>(UMGWidget.FindChildWidget(n"ImgNPC"));
		SwitcherModel = Cast<UCommonActivatableWidgetSwitcher>(UMGWidget.FindChildWidget(n"SwitcherModel"));
		// WBP_Store_Main = Cast<UShopMain>(UMGWidget.FindChildWidget(n"WBP_Store_Main"));

		UUMGExtUserWidget ShopMain = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBP_Store_Main"));
		if (IsValid(ShopMain))
		{
			WBP_Store_Main = Cast<UShopMain>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(UShopMain.Get(), ShopMain));
			ShopTabWndMap.Add(EShopTabType::Merchant, WBP_Store_Main);
		}

		UUMGExtUserWidget TaskMain = Cast<UUMGExtUserWidget>(UMGWidget.FindChildWidget(n"WBP_Store_Task"));
		if (IsValid(TaskMain))
		{
			TS_Wnd = Cast<UTaskSystemWnd>(UNeonClientSysMgr::Get().UIMgr.CreateWndFromChildUserWidget(UTaskSystemWnd.Get(), TaskMain));
			ShopTabWndMap.Add(EShopTabType::Task, TS_Wnd);
		}

		UMGWidget.bIsFocusable = false;
		RegisterUIInputActionByTag(GameplayTags::UI_Action_Escape);

		_InitFuncTabUI();
		_InitData();
	}

	UFUNCTION(BlueprintOverride)
	private void OnShow()
	{
		ListMerchantTab.OnRefreshItemByStep.AddUFunction(this, n"UpdateNPCItem");
		BtnBack.Button.OnClicked.AddUFunction(this, n"_OnClickBackBtn");
		CurrentTabType = EShopTabType::Merchant;
		for (auto Tmp : _ItemTypeTabs)
		{
			Tmp.SetSelectState(Tmp.GetTabIndex() == int32(CurrentTabType));
		}
		SwitcherPanel(CurrentTabType);
		UpdateMerchantList(NPCDataList.Num());

		auto ShopDataSys = UNeonClientSysMgr::Get().ShopDataSys;
		ShopDataSys.SetDefaultShopCfgID(NPCDataList[0].NPCID);
		WBP_Store_Main.Show();
		WidgetFunc::SetImageBrushByUIResID(ImgNPC, NPCDataList[0].NPCLargeIcon, true);
	}

	UFUNCTION(BlueprintOverride)
	private void OnHide()
	{
		ListMerchantTab.OnRefreshItemByStep.Unbind(this, n"UpdateNPCItem");
		BtnBack.Button.OnClicked.Unbind(this, n"_OnClickBackBtn");
		if (!NPCDataList.IsEmpty())
		{
			RefreshTanState(NPCDataList[0].NPCID);
		}
		WBP_Store_Main.Hide();
	}

	private void _InitFuncTabUI()
	{
		auto StoreMain = Cast<UCommonTabItemLv2>(ListModelTab.CreateEntry());
		StoreMain.SetData(FCommonTabItemLv2CfgData(NeonL10N::GetCodeText("ShopMerchant"), int32(EShopTabType::Merchant)));
		StoreMain.OnClickAtTabItem.AddUFunction(this, n"_OnClickAtItemTypeTabItem");
		_ItemTypeTabs.Add(StoreMain);

		// auto StoreTask = Cast<UCommonTabItemLv2>(ListModelTab.CreateEntry());
		// StoreTask.SetData(FCommonTabItemLv2CfgData(NeonL10N::GetCodeText("MerchantTasks"), int32(EShopTabType::Task)));
		// StoreTask.OnClickAtTabItem.AddUFunction(this, n"_OnClickAtItemTypeTabItem");
		// _ItemTypeTabs.Add(StoreTask);
	}

	private void _InitData()
	{
		auto ShopDataSys = UNeonClientSysMgr::Get().ShopDataSys;
		NPCDataList = ShopDataSys.NPCDataList;
		ShopDataSys.SetDefaultShopCfgID(NPCDataList[0].NPCID);
		CurrentId = NPCDataList[0].NPCID;
	}

	UFUNCTION()
	void UpdateNPCItem(UWidget Item, int32 InIndex)
	{
		UShopTabItemLv1 ShopTabItem = Cast<UShopTabItemLv1>(Item);
		if (!IsValid(ShopTabItem))
			return;

		ShopTabItem.SetData(FNeonStoreTabItemCfgData(NPCDataList[InIndex].NPCSmallIcon, NPCDataList[InIndex].NPCID));
		ShopTabItem.OnClickAtTabItem.AddUFunction(this, n"OnShopTabItemConfirm");

		ShopTabItem.SetSelectState(CurrentId == NPCDataList[InIndex].NPCID);
	}

	UFUNCTION()
	private void OnShopTabItemConfirm(UShopTabItemLv1 Item, int32 Index)
	{
		CurrentId = Index;
		auto ShopDataSys = UNeonClientSysMgr::Get().ShopDataSys;
		ShopDataSys.SetDefaultShopCfgID(Index);
		WBP_Store_Main._UpdateItemListDataAndUI(); // 更新选中状态
		WBP_Store_Main.ListItemContainer.RefreshAllItems();
		if(TS_Wnd != nullptr)
		{
			TS_Wnd.SetNpcID(Index);
		}
		RefreshTanState(Index);
		WidgetFunc::SetImageBrushByUIResID(ImgNPC, NPCDataList[Index - 1].NPCLargeIcon, true);
	}

	UFUNCTION()
	private void RefreshTanState(int32 Index)
	{
		TArray<UWidget> UserWidgetArr = ListMerchantTab.GetCanvasPanel().GetAllChildren();

		for (auto& Tmp : UserWidgetArr)
		{
			UShopTabItemLv1 TabItem = Cast<UShopTabItemLv1>(Tmp);
			TabItem.SetSelectState(TabItem.GetTabIndex() == Index);
		}
	}

	UFUNCTION(BlueprintOverride)
	private void OnReceiveInputActionWithTag(FGameplayTag InputTag)
	{
		if (InputTag == GameplayTags::UI_Action_Escape)
		{
			Log("UShopMain OnKeyDown, Escape");
			_OnClickBackBtn();
		}
	}

	UFUNCTION()
	private void _OnClickBackBtn()
	{
		UScriptNeonUIManagerSubsystem UIMgr = UScriptNeonUIManagerSubsystem::Get();
		Hide();
		ViewUtil::ShowWnd(GameMainWndName::GameStartLobby);
	}

	void UpdateMerchantList(const int32& ItemCount)
	{
		ListMerchantTab.SetItemCount(ItemCount);
		RefreshTanState(NPCDataList[0].NPCID);
	}

	UFUNCTION()
	private void _OnClickAtItemTypeTabItem(UCommonTabItemLv2 TypeItem, int32 ClickIndex)
	{
		Log(f"_OnClickAtShopFuncTabItem, TabIndex:{ClickIndex}");

		EShopTabType TabType = EShopTabType(ClickIndex);
		if (CurrentTabType == TabType)
		{
			return;
		}
		SwitcherPanel(TabType);
	}

	private void SwitcherPanel(EShopTabType TabType)
	{
		CurrentTabType = TabType;
		for (auto Tmp : _ItemTypeTabs)
		{
			Tmp.SetSelectState(Tmp.GetTabIndex() == int32(CurrentTabType));
		}
		for(auto& Item : ShopTabWndMap)
		{
			if(Item.GetKey() == CurrentTabType)
			{
				Item.GetValue().Show();
				if(CurrentTabType == EShopTabType::Task)
				{
					TS_Wnd.SetNpcID(CurrentId);
				}
			}
			else
			{
				Item.GetValue().Hide();
			}
		}
		SwitcherModel.SetActiveWidgetIndex(int32(CurrentTabType));
	}
}