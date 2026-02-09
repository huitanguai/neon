namespace LocalPlayerInfoUtil
{
	ANeonPlayerController GetLocalPlayerController()
	{
		APlayerController PC = Gameplay::GetPlayerController(0);
		if (IsValid(PC))
		{
			return Cast<ANeonPlayerController>(PC);
		}
		return nullptr;
	}

	UFUNCTION()
	int64 GetLocalPlayerUID()
	{
		ALyraPlayerController PlayerController = GetLocalPlayerController();
		if (IsValid(PlayerController))
		{
			ALyraPlayerState PlayerState = PlayerController.GetLyraPlayerState();
			if (IsValid(PlayerState))
			{
				return PlayerState.GetPlayerUID();
			}
		}
		return 0;
	}

	UFUNCTION()
	int32 GetDSID()
	{
		return UBILogMgr::Get().NtyPullUpData.DSID;
	}

    // 是否破产
    bool IsPlayerBankruptcy()
    {
        const int32 PlayerTotalAvailableCapital = GetPlayerCommonMoney() + GetPlayerItemTotalSaleValue();
        return PlayerTotalAvailableCapital <= GlobalCfgUtil::GlobalConfigSystemParam.PlayerAmountOfBankruptcy;
    }

    int32 GetPlayerCommonMoney()
    {
        return UNeonClientSysMgr::Get().NeonCharDataSys.GetPlayerMoney(EMoneyType::Common);
    }

    // 玩家可出售物品总价值
	int32 GetPlayerItemTotalSaleValue()
	{
		const auto DepotDataMgr = UNeonClientSysMgr::Get().NeonDepotSys;
		auto ItemList = DepotDataMgr.GetAllItems();
		int32 TotalSaleValue = 0;
		for (auto& Item : ItemList)
		{
			if (DepotDataMgr.CheckCanSellItem(Item))
			{
				TotalSaleValue += (Item.GetItemSellPrice() * Item.GetItemNum());
			}
		}
		return TotalSaleValue;
	}

	TArray<UBackpackItemEntry> GetPlayerBankruptcyItemList()
	{
        TArray<UBackpackItemEntry> ItemList;
		UDTAccessSystem DTMgr = UDTAccessSystem::Get();
		if (IsValid(DTMgr))
		{
			TArray<FName> AllRowNames = DTMgr.GetAllRowNames(DTConfigUtil::BasicSetupTableName);
			for (int32 i = 0; i < AllRowNames.Num(); ++i)
			{
				FTableCfg_BasicSetup BasicSetup;
				DTMgr.FindRow(DTConfigUtil::BasicSetupTableName, AllRowNames[i], BasicSetup);
				if (BasicSetup.IsBankruptcyUse > 0)
				{
					UBackpackItemEntry ItemEntry = NewObject(nullptr, UBackpackItemEntry);
					ItemEntry.SetItemID(BasicSetup.ID);
					ItemEntry.SetItemNum(BasicSetup.AcquisitionQuantity);
					ItemList.Add(ItemEntry);
				}
			}
		}
        return ItemList;
	}
}