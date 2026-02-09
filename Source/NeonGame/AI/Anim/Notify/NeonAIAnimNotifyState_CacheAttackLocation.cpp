#include "NeonAIAnimNotifyState_CacheAttackLocation.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "AI/NeonAISettings.h"
#include "AbilitySystem/Abilities/AI/NeonAIAbilitySettings.h"
#include "AI/Character/NeonAICharacter.h"
#include "Components/SkeletalMeshComponent.h"

void UNeonAIAnimNotifyState_CacheAttackLocation::NotifyBegin(USkeletalMeshComponent* MeshComp,
                                                             UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	CachedAttackLocation(MeshComp);
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
}

void UNeonAIAnimNotifyState_CacheAttackLocation::NotifyTick(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	if (bCachedAttackLocationEveryTick) 
	{
		CachedAttackLocation(MeshComp);
	}
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);
}

void UNeonAIAnimNotifyState_CacheAttackLocation::NotifyEnd(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	ClearCachedAttackLocation(MeshComp);
	Super::NotifyEnd(MeshComp, Animation, EventReference);
}

void UNeonAIAnimNotifyState_CacheAttackLocation::CachedAttackLocation(USkeletalMeshComponent* MeshComp)
{
	if (!MeshComp)
	{
		return;
	}

	AActor* Owner = MeshComp->GetOwner();
	if (!Owner)
	{
		return;
	}

	IAbilitySystemInterface* AbilitySystemInterface = Cast<IAbilitySystemInterface>(Owner);
	if (!AbilitySystemInterface)
	{
		return;
	}

	UAbilitySystemComponent* AbilitySystemComp = AbilitySystemInterface->GetAbilitySystemComponent();
	if (!AbilitySystemComp)
	{
		return;
	}
	// 使用能力系统设置
	const UNeonAIAbilitySettings* AbilitySettings = UNeonAIAbilitySettings::Get();
	if (!AbilitySettings || AbilitySettings->AttackStartEventTags.IsEmpty())
	{
		return;
	}

	FGameplayTag AttackStartEvent = AbilitySettings->AttackStartEventTags.GetByIndex(0);
	FGameplayEventData NewEventData;
	NewEventData.EventTag = AttackStartEvent;
	AbilitySystemComp->HandleGameplayEvent(AttackStartEvent, &NewEventData);
}

void UNeonAIAnimNotifyState_CacheAttackLocation::ClearCachedAttackLocation(USkeletalMeshComponent* MeshComp)
{
	if (!MeshComp)
	{
		return;
	}

	AActor* Owner = MeshComp->GetOwner();
	if (!Owner)
	{
		return;
	}

	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Owner);
	if (!AICharacter)
	{
		return;
	}

	AICharacter->ResetCachedAttackLocation();
}
