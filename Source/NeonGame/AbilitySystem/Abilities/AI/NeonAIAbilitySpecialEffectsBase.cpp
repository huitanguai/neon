#include "NeonAIAbilitySpecialEffectsBase.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Buff/NeonBuffManagerSubsystem.h"

void UNeonAIAbilitySpecialEffectsBase::OnReceivedAttackHitEvent(FGameplayTag EventTag, FGameplayEventData EventData)
{
	Super::OnReceivedAttackHitEvent(EventTag, EventData);

	if (!HitBuffConfig.BuffClass)
	{
		return;
	}

	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!IsValid(AvatarActor) || !AvatarActor->HasAuthority())
	{
		return;
	}

	AActor* TargetActor = const_cast<AActor*>(EventData.Target.Get());
	if (!IsValid(TargetActor))
	{
		const FHitResult HitResult = UAbilitySystemBlueprintLibrary::GetHitResultFromTargetData(EventData.TargetData, 0);
		TargetActor = HitResult.GetActor();
	}

	if (!IsValid(TargetActor))
	{
		return;
	}

	if (UNeonBuffManagerSubsystem* BuffManager = UNeonBuffManagerSubsystem::Get(AvatarActor))
	{
		FBuffContext BuffContext;
		BuffContext.HitResult = UAbilitySystemBlueprintLibrary::GetHitResultFromTargetData(EventData.TargetData, 0);
		BuffManager->AddBuff(TargetActor, HitBuffConfig, BuffContext, AvatarActor);
	}
}
