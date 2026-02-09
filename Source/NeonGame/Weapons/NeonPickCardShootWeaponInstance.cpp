#include "NeonPickCardShootWeaponInstance.h"

#include "NeonPickCardShootWeaponDataAsset.h"
#include "Net/UnrealNetwork.h"

void UNeonPickCardShootWeaponInstance::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	SharedParams.Condition = COND_None;
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, CurCardID,SharedParams);

}

bool UNeonPickCardShootWeaponInstance::GetIsCanDamageMulti()
{
	UNeonPickCardShootWeaponDataAsset* ShootWeaponData = Cast<UNeonPickCardShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return false;
	}
	if (ShootWeaponData->ShootWeaponCardArray.IsValidIndex(CurCardID))
	{
		return ShootWeaponData->ShootWeaponCardArray[CurCardID].bCanDamageMulti;
	}
	else
	{
		return ShootWeaponData->bCanDamageMulti;
	}
}

float UNeonPickCardShootWeaponInstance::GetDamage()
{
	UNeonPickCardShootWeaponDataAsset* ShootWeaponData = Cast<UNeonPickCardShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return 0.f;
	}
	float ReturnValue = ShootWeaponData->Damage;

	if (ShootWeaponData->ShootWeaponCardArray.IsValidIndex(CurCardID))
	{
		if (ShootWeaponData->ShootWeaponCardArray[CurCardID].bChangeBaseDamage)
		{
			ReturnValue = ShootWeaponData->ShootWeaponCardArray[CurCardID].NewBaseDamage;
		}
	}
	return ReturnValue;
}

FNeonCommonDamageConfig UNeonPickCardShootWeaponInstance::GetCommonDamageConfig()
{
	UNeonPickCardShootWeaponDataAsset* ShootWeaponData = Cast<UNeonPickCardShootWeaponDataAsset>(GetWeaponData());
	if (!ShootWeaponData)
	{
		return FNeonCommonDamageConfig();
	}
	FNeonCommonDamageConfig ReturnValue = ShootWeaponData->CommonDamageConfig;

	if (ShootWeaponData->ShootWeaponCardArray.IsValidIndex(CurCardID))
	{
		if (ShootWeaponData->ShootWeaponCardArray[CurCardID].bChangeCommonDamageConfig)
		{
			ReturnValue = ShootWeaponData->ShootWeaponCardArray[CurCardID].CommonDamageConfig;
		}
	}
	return ReturnValue;
	
}

void UNeonPickCardShootWeaponInstance::SetCurCardID(int32 newID)
{
	CurCardID = newID;

}

