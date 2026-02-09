// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Hero/Hero1002/NeonGameplayAbility_WeakReveal.h"

#include "AbilitySystemLog.h"
#include "AkGameplayStatics.h"
#include "NeonScanData.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/Common/NeonAbilityNetworkHelperComponent.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Spawn/Partol/PatrolParty/NeonAISpawnPatrolPartyActor.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Tools/NeonDamageManagerSubsystem.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"


void UNeonGameplayAbility_WeakReveal::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilitySpec& Spec)
{
	// 被动技能初始化！！！！
	if (AbilityConfig)
	{
		AbilityConfig->InitTargetDataFromDataTable();
	}
	Super::OnGiveAbility(ActorInfo, Spec);
}

void UNeonGameplayAbility_WeakReveal::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                      const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                      const FGameplayEventData* TriggerEventData)
{
	if (!AbilityConfig)
	{
		UE_LOG(LogAbilitySystem, Error, TEXT("AbilityConfig is null"));
		K2_EndAbility();
	}

	// Client bind will not trigger
	if (HasAuthority(&ActivationInfo))
	{
		if (UNeonDamageManagerSubsystem* DamageManagerSubsystem = UNeonDamageManagerSubsystem::Get(this))
		{
			DamageManagerSubsystem->OnDamageApplied.AddDynamic(this, &ThisClass::OnDamageAppliedCallback);
		}

		if (UNeonGlobalWeaponSubsystem* GlobalWeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(this))
		{
			GlobalWeaponSubsystem->OnCharacterBulletJump.AddDynamic(this, &ThisClass::OnBulletJumpCallback);
		}
	}
	else
	{
		// Jiale
		if (UNeonAbilityNetworkHelperComponent* NetworkHelperComp = UNeonAbilityNetworkHelperComponent::FindNetworkHelperComponent(GetAvatarActorFromActorInfo()))
		{
			NetworkHelperComp->RegisterEventCallback(GetAssetTags().First()).AddUniqueDynamic(this, &ThisClass::OnAbilityNetEventCallback);
		}
	}
	

	


	
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_WeakReveal::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	// Remove Binding
	if (HasAuthority(&ActivationInfo))
	{
		if (UNeonDamageManagerSubsystem* DamageManagerSubsystem = UNeonDamageManagerSubsystem::Get(this))
		{
			DamageManagerSubsystem->OnDamageApplied.RemoveAll(this);
		}

		if (UNeonGlobalWeaponSubsystem* GlobalWeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(this))
		{
			GlobalWeaponSubsystem->OnCharacterBulletJump.RemoveAll(this);
		}
	}
	
	if (UNeonAbilityNetworkHelperComponent* NetworkHelperComp = UNeonAbilityNetworkHelperComponent::FindNetworkHelperComponent(GetAvatarActorFromActorInfo()))
	{
		NetworkHelperComp->UnregisterEventCallback(GetAssetTags().First());
	}
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_WeakReveal::LaunchProjectiles(const FGameplayTag ActivationTag, const FHitResult& Hit)
{
	// 1. Check that the target can trigger the ability
	if (!AbilityConfig->TargetDataMap.Contains(Hit.GetActor()->GetClass()))
	{
		return;
	}

	// Voice
	SendEventToClient();
	
	FGameplayAbilityTargetData_SingleTargetHit* TargetDataPtr = new FGameplayAbilityTargetData_SingleTargetHit();
	TargetDataPtr->HitResult = Hit;
	
	// 2. Make a handle and add the TargetData
	FGameplayAbilityTargetDataHandle TargetDataHandle;
	TargetDataHandle.Add(TargetDataPtr);
	
	FGameplayEventData Payload;
	Payload.Instigator = GetAvatarActorFromActorInfo();
	Payload.TargetData = TargetDataHandle;

	GetLyraAbilitySystemComponentFromActorInfo()->HandleGameplayEvent(ActivationTag, &Payload);
}

void UNeonGameplayAbility_WeakReveal::OnDamageAppliedCallback(AActor* Target, const FNeonDamageContext& DamageContext,
	const FNeonDamageResult& DamageResult)
{
	if (GetAvatarActorFromActorInfo() != DamageContext.Instigator)
	{
		return;
	}
	
	// 命中敌人
	auto Character = Cast<ANeonAICharacter>(Target);
	if (!Character)
	{
		return;
	} 
	
	if (auto ASC = GetAbilitySystemComponentFromActorInfo())
	{
		// 判断CD
		if (!ASC->HasMatchingGameplayTag(AbilityConfig->PassiveProjectileTag) && AbilityConfig->DamageTypeTags.HasTag(DamageContext.DamageTypeTag))
		{
			
			if (!DamageResult.bWasFatal && Character->IsAlive())
			{
				LaunchProjectiles(AbilityConfig->PassiveTriggerTag, DamageContext.DamageHitResult);
			}
			// ABILITY_LOG(Verbose, TEXT("Hit Character with damage %s: "), *Character->GetName());
		}
	}
}

void UNeonGameplayAbility_WeakReveal::OnBulletJumpCallback(ALyraCharacter* FireCharacter,
	ULyraEquipmentInstance* WeaponEquipmentInstanceInstance, FHitResult& HitResult)
{
	if (auto ASC = GetAbilitySystemComponentFromActorInfo())
	{
		// 判断CD
		if (!ASC->HasMatchingGameplayTag(AbilityConfig->PassiveProjectileTag))
		{
			if (GetAvatarActorFromActorInfo() == FireCharacter)
			{
				if (auto Character = Cast<ANeonAICharacter>(HitResult.GetActor()))
				{
					// 击中怪物！
					LaunchProjectiles(AbilityConfig->PassiveTriggerTag, HitResult);
				}
			}
		}
	}
	
}

void UNeonGameplayAbility_WeakReveal::OnAbilityNetEventCallback(const FNeonAbilityNetEvent& EventData)
{
	// Client
	UE_LOG(LogAbilitySystem, Verbose, TEXT("Passive Weak reveal Voice played for %s"), *GetNameSafe(GetAvatarActorFromActorInfo()));

	if (IsLocallyControlled() && AbilityConfig->Voice_Passive)
	{
		int32 SoundID = UAkGameplayStatics::PostEvent(
			AbilityConfig->Voice_Passive,
			GetAvatarActorFromActorInfo(),
			0,
			FOnAkPostEventCallback(),
			true
		);
	}
}

void UNeonGameplayAbility_WeakReveal::SendEventToClient()
{
	if (UNeonAbilityNetworkHelperComponent* NetworkHelperComp = UNeonAbilityNetworkHelperComponent::FindNetworkHelperComponent(GetAvatarActorFromActorInfo()))
	{
		FNeonAbilityNetEventPayload EventPayload = FNeonAbilityNetEventPayload();
		NetworkHelperComp->SendEventToClient(GetAssetTags().First(), EventPayload);
	}
}

