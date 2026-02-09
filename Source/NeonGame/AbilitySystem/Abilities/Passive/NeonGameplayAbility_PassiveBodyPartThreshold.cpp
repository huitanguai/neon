// 被动技能：部位血量阈值触发主动 GA 并挂 Tag。

#include "NeonGameplayAbility_PassiveBodyPartThreshold.h"
#include "AbilitySystemComponent.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Base/Hit/NeonHitCommon.h"

UNeonGameplayAbility_PassiveBodyPartThreshold::UNeonGameplayAbility_PassiveBodyPartThreshold(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UNeonGameplayAbility_PassiveBodyPartThreshold::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!Avatar || !HasAuthority(&ActivationInfo))
	{
		return;
	}

	if (UHitReactionComponent* HitComp = UNeonHitCommon::GetHitReactionComponent(Avatar))
	{
		TriggeredParts.Reset();
		HitComp->OnBodyPartHealthChanged.AddUniqueDynamic(this, &UNeonGameplayAbility_PassiveBodyPartThreshold::OnBodyPartHealthChanged);
	}
}

void UNeonGameplayAbility_PassiveBodyPartThreshold::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (AActor* Avatar = GetAvatarActorFromActorInfo())
	{
		if (UHitReactionComponent* HitComp = UNeonHitCommon::GetHitReactionComponent(Avatar))
		{
			HitComp->OnBodyPartHealthChanged.RemoveDynamic(this, &UNeonGameplayAbility_PassiveBodyPartThreshold::OnBodyPartHealthChanged);
		}
	}
	TriggeredParts.Reset();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_PassiveBodyPartThreshold::OnBodyPartHealthChanged(const FName& BodyPartName, float OldValue, float NewValue)
{
	if (!GetOwningActorFromActorInfo() || !HasAuthority(&CurrentActivationInfo))
	{
		return;
	}

	UHitReactionComponent* HitComp = UNeonHitCommon::GetHitReactionComponent(GetOwningActorFromActorInfo());
	UHitReactionDataAsset* HitDA = HitComp ? HitComp->GetHitReactionData() : nullptr;
	if (!HitComp || !HitDA)
	{
		return;
	}

	float ThresholdPercent = 0.f;
	if (!HitDA->GetPassiveThresholdPercentForPart(BodyPartName, ThresholdPercent))
	{
		return;
	}

	TryTriggerFromPartHealth(HitComp, BodyPartName, NewValue, ThresholdPercent);
}

void UNeonGameplayAbility_PassiveBodyPartThreshold::TryTriggerFromPartHealth(UHitReactionComponent* HitComp, const FName& BodyPartName, float CurrentHealth, float ThresholdPercent)
{
	const float MaxHealth = static_cast<float>(HitComp->GetMaxBodyPartHealth(BodyPartName));
	if (MaxHealth <= 0.f)
	{
		return;
	}

	const float Percent = (CurrentHealth / MaxHealth) * 100.f;

	if (Percent >= ThresholdPercent)
	{
		if (bCanTriggerAgainAfterHeal)
		{
			TriggeredParts.Remove(BodyPartName);
		}
		return;
	}

	if (TriggeredParts.Contains(BodyPartName))
	{
		return;
	}

	TriggeredParts.Add(BodyPartName);
	TriggerActiveAbilityAndAddTag();
}

void UNeonGameplayAbility_PassiveBodyPartThreshold::TriggerActiveAbilityAndAddTag()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC || ActiveAbilityTags.IsEmpty())
	{
		// 即使没有 ASC 或未配置主动技能 Tag，也不要提前 return，
		// 后续仍可能只依靠状态 Tag 驱动行为树/动画。
		if (StateTagToAdd.IsValid() && ASC)
		{
			// 使用 SetLooseGameplayTagCount 直接写入 ASC 的 LooseGameplayTags，
			// 确保 GameplayTagCountContainer 中有计数，行为树装饰器的 HasMatchingGameplayTag 能检测到。
			ASC->SetLooseGameplayTagCount(StateTagToAdd, 1);
		}
		return;
	}

	TArray<FGameplayAbilitySpec*> Specs;
	ASC->GetActivatableGameplayAbilitySpecsByAllMatchingTags(ActiveAbilityTags, Specs, false);
	if (Specs.Num() > 0)
	{
		ASC->TryActivateAbility(Specs[0]->Handle);
	}

	if (StateTagToAdd.IsValid())
	{
		// 使用 SetLooseGameplayTagCount 直接写入 ASC 的 LooseGameplayTags，
		// 确保 GameplayTagCountContainer 中有计数，行为树装饰器的 HasMatchingGameplayTag 能检测到。
		ASC->SetLooseGameplayTagCount(StateTagToAdd, 1);
	}
}
