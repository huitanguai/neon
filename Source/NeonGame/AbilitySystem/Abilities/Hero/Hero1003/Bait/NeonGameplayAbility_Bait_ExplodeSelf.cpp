// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_Bait_ExplodeSelf.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "LyraLogChannels.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Character/LyraCharacter.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Messages/LyraNotificationMessage.h"
#include "Messages/LyraVerbMessage.h"
#include "RootMotion/VMM_GameplayAbility_Locomotion.h"
#include "Base/Hit/NeonHitCommon.h"

bool UNeonGameplayAbility_Bait_ExplodeSelf::bDebugTrace = false;
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Neon_Bait_ExplodeSelf, "Lyra.Neon.Bait.ExplodeSelf");

void UNeonGameplayAbility_Bait_ExplodeSelf::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	GetLyraAbilitySystemComponentFromActorInfo()->AbilityEndedCallbacks.AddUObject(this, &ThisClass::OnGameplayAbilityEnd);
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	K2_EndAbility();
}

void UNeonGameplayAbility_Bait_ExplodeSelf::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (GetOwningActorFromActorInfo() && UGameplayMessageSubsystem::HasInstance(GetOwningActorFromActorInfo()))
	{
		FLyraVerbMessage Message;
		Message.Verb = TAG_Neon_Bait_ExplodeSelf;
		Message.Instigator = GetOwningActorFromActorInfo()->GetInstigator();
		UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(GetOwningActorFromActorInfo());
		MessageSystem.BroadcastMessage(Message.Verb, Message);
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_Bait_ExplodeSelf::OnGameplayAbilityEnd(UGameplayAbility* Ability)
{
	if (Ability->GetCurrentAbilitySpecHandle() == GetCurrentAbilitySpecHandle())
	{
		if (GetAvatarActorFromActorInfo() && !GetAvatarActorFromActorInfo()->IsPendingKillPending())
		{
			GetAvatarActorFromActorInfo()->Destroy();
		}
	}
}

#if WITH_EDITORONLY_DATA
FAutoConsoleCommand UNeonGameplayAbility_Bait_ExplodeSelf::DebugTraceCommand(
	TEXT("ExplodeSelf.DebugTrace"),
	TEXT("Enable/Disable ExplodeSelf trace debug visualization (0=off, 1=on)"),
	FConsoleCommandWithArgsDelegate::CreateStatic(&UNeonGameplayAbility_Bait_ExplodeSelf::ToggleDebugTrace)
);

void UNeonGameplayAbility_Bait_ExplodeSelf::ToggleDebugTrace(const TArray<FString>& Args)
{
	if (Args.Num() > 0)
	{
		bDebugTrace = FCString::Atoi(*Args[0]) != 0;
		UE_LOG(LogTemp, Log, TEXT("ExplodeSelf Trace Debug: %s"), bDebugTrace ? TEXT("Enabled") : TEXT("Disabled"));
	}
}
#endif
