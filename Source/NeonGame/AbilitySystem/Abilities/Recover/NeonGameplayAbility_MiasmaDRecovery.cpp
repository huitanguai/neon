// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_MiasmaDRecovery.h"
#include "Engine/CurveTable.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"

float UNeonGameplayAbility_MiasmaDRecovery::GetCurveData(FName RowName, int32 Lv)
{
	float OutputData = 0;
	float Level = Lv;
	if (MiasmaDCurveTable)
	{
		FCurveTableRowHandle CurveTableHandle;
		CurveTableHandle.CurveTable = MiasmaDCurveTable;
		CurveTableHandle.RowName = FName(RowName);
		if (!CurveTableHandle.Eval(Level, &OutputData, FString("")))
		{
			NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("ErrorRowName--MiasmaDCurveTable--%s--%f"), *RowName.ToString(), Level);
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("EmptyCurve--MiasmaDCurveTable--%s--%f"), *RowName.ToString(), Level);
	}
	return OutputData;
}

float UNeonGameplayAbility_MiasmaDRecovery::GetGEClassLevel(TSubclassOf<UGameplayEffect> GEClass)
{
	ALyraCharacter* LChara = GetLyraCharacterFromActorInfo();
	if (!IsValid(LChara)) return 1;
	ULyraAbilitySystemComponent* LASC = LChara->GetLyraAbilitySystemComponent();
	if (!IsValid(LASC)) return 1;

	FGameplayEffectQuery Query;
	float EffectLevel = 1;
	//在查询中指定EffectDefinition
	Query.EffectDefinition = GEClass;
	//使用查询对象获取所有匹配的、激活的GE的句柄
	TArray<FActiveGameplayEffectHandle> ActiveHandles = LASC->GetActiveEffects(Query);

	if (ActiveHandles.Num() > 0)
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Miasma Found %d active instances of effect '%s'"), ActiveHandles.Num(), *GEClass->GetName());
		//遍历所有找到的句柄
		for (const FActiveGameplayEffectHandle& Handle : ActiveHandles)
		{
			const FActiveGameplayEffect* ActiveEffect = LASC->GetActiveGameplayEffect(Handle);
			if (ActiveEffect)
			{
				// 6. 从激活效果的Spec中获取等级
				EffectLevel = ActiveEffect->Spec.GetLevel();
				NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Miasma  - An instance of this effect has Level: %f"), EffectLevel);
			}
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonCharacterAbility, Log, TEXT("Miasma No active instances found for effect '%s'"), *GEClass->GetName());
	}
	return EffectLevel;
}
