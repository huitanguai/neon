
#include "NeonItemMountInfo.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"

TArray<int32> UNeonPlayerItemConfigData::GetWeaponItemIDs(EGameDifficultyLevel DifLevel)
{
	TArray<int32> InWeaponItemIDs;
	if (!MountInfos.IsEmpty())
	{
		if (FNeonItemMountData* ItemMountData = MountInfos.Find(DifLevel))
		{
			InWeaponItemIDs = ItemMountData->WeaponItemIDs;
		}
	}
	NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("%hs, WeaponItemIDs Num=%d"), __FUNCTION__, InWeaponItemIDs.Num());
	return InWeaponItemIDs;
}

TMap<int32, int32> UNeonPlayerItemConfigData::GetNormalItemIDs(EGameDifficultyLevel DifLevel, ENeonRespawnType RespawnType)
{
	TMap<int32, int32> ItemQuantity;
	if (!MountInfos.IsEmpty())
	{
		if (FNeonItemMountData* ItemMountData = MountInfos.Find(DifLevel))
		{
			for (const auto& Pair :ItemMountData->NormalItemIDs)
			{
				TMap<ENeonRespawnType, int32> ItemReset = Pair.Value.ItemQuantity;
				if (int32* ItemCount = ItemReset.Find(RespawnType))
				{
					ItemQuantity.Add(Pair.Key, *ItemCount);
				}
				else if (int32* IintCount = ItemReset.Find(ENeonRespawnType::InitSpawn))
				{
					// 没有配置复活时道具数量, 则直接读取初始数量
					ItemQuantity.Add(Pair.Key, *IintCount);
				}
			}
		}
	}

	return ItemQuantity;
}

float UNeonPlayerItemConfigData::GetZeroResumeTime(EGameDifficultyLevel DifLevel)
{
	if (!MountInfos.IsEmpty())
	{
		if (FNeonItemMountData* ItemMountData = MountInfos.Find(DifLevel))
		{
			return ItemMountData->ZeroResumeTime;
		}
	}

	return 5.0f;
}

bool UNeonPlayerItemConfigData::ChangeWeaponItemID(int32 ItemID, int32 SlotIndex, EGameDifficultyLevel DifLevel)
{
	if (ItemID <= 0 || SlotIndex<0)
	{
		NEON_UE_LOG(this, LogNeonSkill, Error, TEXT("%hs, ItemID: %d, SlotIndex: %d"), __FUNCTION__, ItemID, SlotIndex);
		return false;
	}

	if (!MountInfos.IsEmpty())
	{
		if (FNeonItemMountData* ItemMountData = MountInfos.Find(DifLevel))
		{
			if (ItemMountData->WeaponItemIDs.IsValidIndex(SlotIndex))
			{
				ItemMountData->WeaponItemIDs[SlotIndex] = ItemID;
				NEON_UE_LOG(this, LogNeonSkill, Log, TEXT("%hs, WeaponItemIDs set success, ItemID: %d, SlotIndex: %d, WeaponItemIDs Num=%d"), __FUNCTION__, ItemID, SlotIndex, ItemMountData->WeaponItemIDs.Num());
				return true;
			}
		}
	}

	NEON_UE_LOG(this, LogNeonSkill, Error, TEXT("%hs, MountInfos IsEmpty"), __FUNCTION__);
	return false;
}