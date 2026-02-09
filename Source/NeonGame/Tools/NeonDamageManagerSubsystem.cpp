// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonDamageManagerSubsystem.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystemInterface.h"
#include "NeonCustomGameplayCueManager.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/DamageType.h"

UNeonDamageManagerSubsystem* UNeonDamageManagerSubsystem::Get(const UObject* WorldContextObject)
{
	if (!WorldContextObject) return	nullptr;
	if (UWorld* World = WorldContextObject->GetWorld())
	{
		return World->GetSubsystem<UNeonDamageManagerSubsystem>();
	}
	return nullptr;
}

FNeonDamageResult UNeonDamageManagerSubsystem::ApplyDamage(AActor* Target, const FNeonDamageContext& DamageContext)
{
	if (!IsValid(Target))
	{
		return FNeonDamageResult();
	}

	// 判断目标是否实现了ASC接口
	//IAbilitySystemInterface* ASCInterface = Cast<IAbilitySystemInterface>(Target);
	FNeonDamageResult DamageResult;

	// 新的伤害计算方式
	DamageResult = ApplyDamageInner(Target, DamageContext);

// 	if (UseGemeplayEffect)
// 	{// 之前的施加GE伤害计算先保留
// 		if (ASCInterface && ASCInterface->GetAbilitySystemComponent())
// 		{
// 			DamageResult = HandleASCDamage(Target, DamageContext);
// 		}
// 		else
// 		{
// 			DamageResult = HandleNonASCDamage(Target, DamageContext);
// 		}
// 	}
// 	else
// 	{// 新的伤害计算方式
// 		DamageResult = ApplyDamageInner(Target, DamageContext);
// 	}

	// 广播伤害事件
	OnDamageApplied.Broadcast(Target, DamageContext, DamageResult);
	if (DamageResult.bWasFatal)
	{
		OnDamageKilled.Broadcast(Target, DamageContext, DamageResult);
	}

	return DamageResult;
}

// FNeonDamageResult UNeonDamageManagerSubsystem::HandleASCDamage(AActor* Target, const FNeonDamageContext& DamageContext)
// {
// 	 FNeonDamageResult Result;
//     
//     UAbilitySystemComponent* TargetASC = Cast<IAbilitySystemInterface>(Target)->GetAbilitySystemComponent();
//     if (!TargetASC)
//     {
//         return Result;
//     }
// 	
//     // 获取Source ASC
//     UAbilitySystemComponent* SourceASC = nullptr;
//     if (DamageContext.Instigator.IsValid())
//     {
//         SourceASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(DamageContext.Instigator.Get());
//     }
//     
//     if (!SourceASC)
//     {
//         SourceASC = TargetASC;
//     }
// 
// 	bool bIsAliveBeforeDamage = true;
// 	ANeonCharacterBase* TargetCharacter = Cast<ANeonCharacterBase>(Target);
// 	if (TargetCharacter)
// 	{
// 		bIsAliveBeforeDamage = TargetCharacter->IsAlive();
// 	}
// 
// 	if (DamageContext.DamageApplyType == ENeonDamageApplyType::GESpec)
// 	{
// 		// 应用效果
// 		Result.AppliedEffects.Add(SourceASC->ApplyGameplayEffectSpecToTarget(DamageContext.GameplayEffectSpec, TargetASC));
// 	}
//     else if (DamageContext.DamageApplyType == ENeonDamageApplyType::GEClass && DamageContext.GameplayEffectClass)
//     {
//         FGameplayEffectContextHandle SourceEffectContext = SourceASC->MakeEffectContext();
// 		
// 		// 添加HitResult到已存在的Context
// 		if (DamageContext.DamageHitResult.bBlockingHit)
// 		{
//             SourceEffectContext.AddHitResult(DamageContext.DamageHitResult, true);
// 		}
//         if (DamageContext.DamageCausersAddtional.Get())
//         {
//             SourceEffectContext.AddSourceObject(DamageContext.DamageCausersAddtional.Get());
//         }
// 
//         FGameplayEffectSpec GESpec(DamageContext.GameplayEffectClass.GetDefaultObject(), SourceEffectContext, DamageContext.GameplayEffectLevel);
// 		if (DamageContext.DamageTypeTag.IsValid())
// 		{
//             GESpec.AddDynamicAssetTag(DamageContext.DamageTypeTag);
// 		}
//     	
// 		// 应用效果
// 		Result.AppliedEffects.Add(SourceASC->ApplyGameplayEffectSpecToTarget(GESpec, TargetASC));
//     }
//     else
//     {
//         // 简单伤害逻辑
//         UGameplayEffect* DamageEffect = NewObject<UGameplayEffect>();
//         DamageEffect->DurationPolicy = EGameplayEffectDurationType::Instant;
// 
//         FGameplayModifierInfo DamageInfo;
//         DamageInfo.Attribute = ULyraHealthSet::GetDamageAttribute();
//         DamageInfo.ModifierOp = EGameplayModOp::Additive;
//         DamageInfo.ModifierMagnitude = FScalableFloat(DamageContext.Damage);
//         DamageEffect->Modifiers.Add(DamageInfo);
// 
//         FGameplayEffectContextHandle EffectContext = SourceASC->MakeEffectContext();
//         EffectContext.AddInstigator(DamageContext.Instigator.Get(), DamageContext.DamageCauser.Get());
// 
//         if (DamageContext.DamageHitResult.bBlockingHit)
//         {
//             EffectContext.AddHitResult(DamageContext.DamageHitResult);
//         }
// 
//         FGameplayEffectSpec DamageSpec(DamageEffect, EffectContext, 1.0f);
//         Result.AppliedEffects.Add(SourceASC->ApplyGameplayEffectSpecToTarget(DamageSpec, TargetASC));
//     }
// 
//     Result.ActualDamage = DamageContext.Damage;
// 
// 	//死亡
// 	bool bIsAliveAfterDamage = true;
// 	if (TargetCharacter)
// 	{
// 		bIsAliveAfterDamage = TargetCharacter->IsAlive();
// 		if (!bIsAliveAfterDamage && bIsAliveBeforeDamage)
// 		{
// 			Result.bWasFatal = true;
// 		}
// 	}
// 	
//     return Result;
// }
// 
// FNeonDamageResult UNeonDamageManagerSubsystem::HandleNonASCDamage(AActor* Target,
//                                                                   const FNeonDamageContext& DamageContext)
// {
// 	FNeonDamageResult Result;
// 
// 	Result.ActualDamage = 0.f;
// 	if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(Target))
// 	{
// 		Result = DamageableTarget->ReceiveDamage(DamageContext);
// 	}
// 
// 	return Result;
// }

FNeonDamageResult UNeonDamageManagerSubsystem::ApplyDamageInner(AActor* Target, const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult Result;

	if (INeonDamageHandlerInterface* DamageableTarget = Cast<INeonDamageHandlerInterface>(Target))
	{
		Result = DamageableTarget->ReceiveDamage(DamageContext);
	}
	else
	{// 一般不会走到，用UE原生伤害机制作为兜底
		FPointDamageEvent DamageEvent;
		DamageEvent.Damage = DamageContext.Damage;
		DamageEvent.DamageTypeClass = UDamageType::StaticClass(); // 使用默认的 DamageType

		AController* InstigatorController = nullptr;
		if (ACharacter* Character = Cast<ACharacter>(DamageContext.Instigator.Get()))
		{
			InstigatorController = Character->GetController();
		}
		Target->TakeDamage(DamageContext.Damage, DamageEvent, InstigatorController, DamageContext.DamageCauser.Get());
	}
	return Result;
}