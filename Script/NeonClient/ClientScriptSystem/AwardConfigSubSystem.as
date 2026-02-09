struct FLocalAwardConfig
{
	FLocalAwardConfig(int32 InItemId, int32 InNum)
	{
		ItemID = InItemId;
		ItemNum = InNum;
	}
	int32 ItemID;
	int32 ItemNum;
}

class UAwardConfigSubSystem : UScriptSystemBase
{
	private const FString AwardDTPath = "/Game/Gameplay/CfgTableExportData/DT_Reward.DT_Reward";
	private const int32 PreAllocateListNum = 6;

	private UDataTable AwardConfigTable;
	private TArray<FLocalAwardConfig> LocalConvertList;

	UFUNCTION(BlueprintOverride)
	private void OnPostInit()
	{
		Log("UAwardSubSystem::OnPostInit");
	}

	UFUNCTION(BlueprintOverride)
	private void OnAllScriptSysteFinishInit()
	{
		Log("UAwardSubSystem::OnAllScriptSysteFinishInit");

		AwardConfigTable = Cast<UDataTable>(LoadObject(nullptr, AwardDTPath));
		LocalConvertList.Reserve(PreAllocateListNum);
	}

	UFUNCTION(BlueprintOverride)
	private void OnPreDestroy()
	{
		Log("UAwardSubSystem::OnPreDestroy");

		AwardConfigTable = nullptr;
		LocalConvertList.Empty();
	}

	TArray<UBackpackItemEntry> GetAwardItemEntryList(const int32 InAwardId)
	{
		TArray<UBackpackItemEntry> ItemList;
		FString TempString = String::Conv_IntToString(InAwardId);
		FTableCfg_Reward AwardItem;
		if (AwardConfigTable != nullptr && AwardConfigTable.FindRow(FName(TempString), AwardItem))
		{
			ConvertAwardItemList(AwardItem);
			for (auto& LocalItem : LocalConvertList)
			{
				if (LocalItem.ItemID > 0)
				{
					UBackpackItemEntry ItemEntry = NewObject(this, UBackpackItemEntry);
					ItemEntry.SetItemID(LocalItem.ItemID);
					ItemEntry.SetItemNum(LocalItem.ItemNum);
					ItemList.Add(ItemEntry);
				}
			}
		}
		return ItemList;
	}

	private void ConvertAwardItemList(const FTableCfg_Reward& InAwardItem)
	{
		LocalConvertList.Reset();
		LocalConvertList.Add(FLocalAwardConfig(InAwardItem.Reward1ID, InAwardItem.Num1));
		LocalConvertList.Add(FLocalAwardConfig(InAwardItem.Reward2ID, InAwardItem.Num2));
		LocalConvertList.Add(FLocalAwardConfig(InAwardItem.Reward3ID, InAwardItem.Num3));
		LocalConvertList.Add(FLocalAwardConfig(InAwardItem.Reward4ID, InAwardItem.Num4));
		LocalConvertList.Add(FLocalAwardConfig(InAwardItem.Reward5ID, InAwardItem.Num5));
		LocalConvertList.Add(FLocalAwardConfig(InAwardItem.Reward6ID, InAwardItem.Num6));
	}
}