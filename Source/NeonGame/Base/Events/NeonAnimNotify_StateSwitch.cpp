// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAnimNotify_StateSwitch.h"

#include "imgui.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/ThrowGrenade/NeonGameplayAbility_ThrowGrenade.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Character/LyraCharacter.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"


UNeonAnimNotify_ExitGrenadeAimState::UNeonAnimNotify_ExitGrenadeAimState()
{
	
}

void UNeonAnimNotify_ExitGrenadeAimState::NotifyBegin(class UAnimInstance* AnimInstance)
{
	
}

void UNeonAnimNotify_ExitGrenadeAimState::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                                 const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	ALyraCharacter * LyraCharacter = Cast<ALyraCharacter>(MeshComp->GetOwner());
	if (!LyraCharacter)
	{
		return;
	}
	LyraCharacter->GetNeonCharacterState().RemoveState(ENeonCharacterState::ThrowingGrenade);

	ULyraAbilitySystemComponent* LyraAbilitySystemComponent = LyraCharacter->GetLyraAbilitySystemComponent();
	if (!LyraAbilitySystemComponent)
	{
		return;
	}
	if (!(LyraCharacter->GetNeonCharacterState().bHoldGun || LyraCharacter->GetNeonCharacterState().bDive))
	{
		FGameplayAbilitySpec* GameplayAbilitySpec = LyraAbilitySystemComponent->GetAbilitySpecByInputTag(FGameplayTag::RequestGameplayTag(FName(TEXT("InputTag.Ability.Neon.Sprint"))));
		if (GameplayAbilitySpec != nullptr && (GameplayAbilitySpec->InputHold || (!(LyraCharacter->bHoldSprint) && (LyraCharacter->bInputPressSprint))))
		{
			//FGameplayEventData EventData;
			//LyraAbilitySystemComponent->HandleGameplayEvent(UNeonGameplayGlobalGameSetting::GetTriggerTagSprint(), &EventData);
			LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeSprint(), false);
		}
		else
		{
			LyraCharacter->SetGait4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionGaitModeRun(), false);
		}
		LyraCharacter->SetRotationMode4GameplayTag(UNeonGameplayGlobalGameSetting::GetLocomotionRotationModePivotal());
	}
}

void UNeonAnimNotify_ExitGrenadeAimState::NotifyEnd(class UAnimInstance* AnimInstance)
{
	
}
