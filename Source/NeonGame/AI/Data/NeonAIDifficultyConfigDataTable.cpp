#include "NeonAIDifficultyConfigDataTable.h"

FNeonAIDifficultyConfigTableRow::FNeonAIDifficultyConfigTableRow()
{
	for (int i = 0; i < static_cast<int32>(ENeonMonsterSizeType::Max); i++)
	{
		GeneralSpawnConfigs.Add((ENeonMonsterSizeType)i, FNeonAIDifficultyConfig_GeneralSpawn());
	}

	for (int i = 0; i < static_cast<int32>(ENeonAIHiveType::Max); i++)
	{
		HiveConfigs.Add((ENeonAIHiveType)i, FNeonAIDifficultyConfig_Hive());
	}

	for (int i = 0; i < static_cast<int32>(ENeonAIInvasionEventType::Max); i++)
	{
		InvasionConfigs.AddDefaulted_GetRef().InvasionType = (ENeonAIInvasionEventType)i;
	}
}

bool UNeonAIDifficultyConfigDataRegistry::ResolveDataRegistryId(FDataRegistryLookup& OutLookup,
	const FDataRegistryId& ItemId, const uint8** PrecachedDataPtr) const
{
	return Super::ResolveDataRegistryId(OutLookup, ItemId, PrecachedDataPtr);
}

FName UNeonAIDifficultyConfigDataRegistry::MapIdToResolvedName(const FDataRegistryId& ItemId,
	const UDataRegistrySource* RegistrySource) const
{
	return Super::MapIdToResolvedName(ItemId, RegistrySource);
}
