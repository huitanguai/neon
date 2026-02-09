
#include "NeonSkillGABase_WithEquip.h"
#include "AbilitySystemComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Interaction/LyraInteractionDurationMessage.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "AbilitySystem/Abilities/Ultimate/SkillBar/NeonSkillBarComponent.h"
#include "Player/NeonHeroSkillDefine.h"
#include "LyraLogChannels.h"
#include "Abilities/Tasks/AbilityTask_WaitInputRelease.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/NeonAbilitySystemBlueprintLibrary.h"
#include "AbilitySystem/GE/NeonGameplayEffect_Cooldown.h"
#include "Tools/NeonLogSetting.h"

void UNeonSkillGABase_WithEquip::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (CooldownPolicy == StartCooldownOnActivation)
	{
		K2_CommitAbilityCooldown();
	}

	if (CostPolicy == ApplyCostOnActivation)
	{
		K2_CommitAbilityCost();
	}

	// 绑定按键释放事件
	WaitInputRelease = UAbilityTask_WaitInputRelease::WaitInputRelease(this, false);
	WaitInputRelease->OnRelease.AddUniqueDynamic(this, &ThisClass::WaitInputReleaseCallBack);
	WaitInputRelease->Activate();

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonSkillGABase_WithEquip::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (CooldownPolicy == StartCooldownOnEndAbility)
	{
		K2_CommitAbilityCooldown();
	}

	if (CostPolicy == ApplyCostOnEndAbility)
	{
		K2_CommitAbilityCost();
	}
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UNeonSkillGABase_WithEquip::CheckCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (UNeonAbilitySystemBlueprintLibrary::IsInfiniteCooldownAndChargesEnabled(GetLyraAbilitySystemComponentFromActorInfo()))
	{
		return true;
	}
		
	return Super::CheckCooldown(Handle, ActorInfo, OptionalRelevantTags);
}

void UNeonSkillGABase_WithEquip::ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (UNeonAbilitySystemBlueprintLibrary::IsInfiniteCooldownAndChargesEnabled(GetLyraAbilitySystemComponentFromActorInfo()))
	{
		return;
	}
	
	if (HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
	{
		// 通过GESpec使技能冷却
		FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(Handle, ActorInfo, ActivationInfo, UNeonGameplayEffect_Cooldown::StaticClass(), 1.f);
		if (SpecHandle.IsValid())
		{
			SpecHandle.Data->SetStackCount(1);
			SpecHandle.Data->DynamicGrantedTags.AppendTags(GetCooldownTags() == nullptr ? FGameplayTagContainer() : *GetCooldownTags());
			SpecHandle.Data->AppendDynamicAssetTags(GetCooldownTags() == nullptr ? FGameplayTagContainer() : *GetCooldownTags());
			SpecHandle.Data->SetDuration(SkillCD, true);
			ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, SpecHandle);
		}
	}
}

void UNeonSkillGABase_WithEquip::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	Super::ApplyCost(Handle, ActorInfo, ActivationInfo);

	// 战略大招需要消耗次数
	if (SkillType == ENeonHeroSkillType::HST_Ultimate)
	{
		if (AController* Controller = GetControllerFromActorInfo())
		{
			if (UNeonSkillBarComponent* SkillBarComp = UNeonSkillBarComponent::FindSkillBarComp(Controller))
			{
				// 消耗战略大招次数 & 开始自动恢复
				SkillBarComp->ConsumeUltChargeAndStartAutoRecovery();
			}
		}
	}
}

const FGameplayTagContainer* UNeonSkillGABase_WithEquip::GetCooldownTags() const
{
	UGameplayEffect* CDGE = GetCooldownGameplayEffect();
	if (CDGE)
	{
		NEON_UE_LOG(this, LogNeonAbilitySystem, Warning, TEXT("NeonGameplayAbility don't need Cooldown Effect"));
	}

	if (GetAssetTags().IsEmpty())
	{
		NEON_UE_LOG(this, LogNeonAbilitySystem, Warning, TEXT("NeonGameplayAbility cooldown need AssetTags"));
	}

	return &GetAssetTags();
}

void UNeonSkillGABase_WithEquip::WaitInputReleaseCallBack(float TimeHeld)
{
	if (CooldownPolicy == StartCooldownWhenInputRelease)
	{
		K2_CommitAbilityCooldown();
	}

	if (CostPolicy == ApplyCostWhenInputRelease)
	{
		K2_CommitAbilityCost();
	}

	K2_WaitInputReleaseCallBack(TimeHeld);
}

void UNeonSkillGABase_WithEquip::PopEquipmentAfterEmit_Implementation() const
{
	if (IsLocallyControlled())
	{
		UNeonSkillBarComponent* SkillBarComponent = UNeonSkillBarComponent::FindSkillBarComp(GetControllerFromActorInfo());
		if (SkillBarComponent && SkillBarComponent->IsUnequipItemAtOnce(static_cast<int32>(ENeonHeroSkillType::HST_Ultimate)))
		{
			if (ULyraEquipmentManagerComponent* EquipmentManagerComp = SkillBarComponent->FindEquipmentManager())
			{
				EquipmentManagerComp->Client_PopEquipment(ENeonEquipmentStackID::MainHand, ENeonEquipmentStackSource::SkillBar);
			}
		}
	}
}