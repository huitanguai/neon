#include "FGameplayAbilityTargetData_Water.h"

FGameplayAbilityTargetDataHandle FGameplayAbilityTargetData_Water::MakeTargetDataHandle(float InWaterDepth)
{
	FGameplayAbilityTargetDataHandle ReturnDataHandle;

	/** Note: These are cleaned up by the FGameplayAbilityTargetDataHandle (via an internal TSharedPtr) */
	FGameplayAbilityTargetData_Water* Data = new FGameplayAbilityTargetData_Water();
	Data->WaterDepth = InWaterDepth;
	ReturnDataHandle.Add(Data);

	return ReturnDataHandle;
}

bool FGameplayAbilityTargetData_Water::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	Ar << WaterDepth;

	bOutSuccess = true;
	return true;
}
