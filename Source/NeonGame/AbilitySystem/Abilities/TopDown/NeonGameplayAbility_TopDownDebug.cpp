// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_TopDownDebug.h"

#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/LyraPlayerController.h"

UNeonGameplayAbility_TopDownDebug::UNeonGameplayAbility_TopDownDebug(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;
}

void UNeonGameplayAbility_TopDownDebug::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                        const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);


	auto PC = Cast<ALyraPlayerController>(GetControllerFromActorInfo());
	if (GetWorld() && GetControllerFromActorInfo())
	{
		UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("gdt.ToggleMouse"), PC);
	}
	K2_EndAbility();
}

