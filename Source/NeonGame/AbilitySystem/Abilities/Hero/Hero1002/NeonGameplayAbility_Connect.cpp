// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Hero/Hero1002/NeonGameplayAbility_Connect.h"

#include "NeonScanComponent.h"
#include "NeonScanLibrary.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AI/Character/NeonAICharacter.h"


void UNeonGameplayAbility_Connect::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                    const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                    const FGameplayEventData* TriggerEventData)
{
	if (!ValidateAbilityConfig())
	{
		return;
	}
	ScanComponent = GetOrInitScanComponent();
	
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_Connect::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (!CurrentActorInfo)
	{
		Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
		return;
	}

	// 清理本地UI
	if (IsLocallyControlled() && ScanComponent)
	{
		ScanComponent->ClearAllIndicators();
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_Connect::LaunchProjectiles(FGameplayTag ActivationTag, const TArray<AActor*>& Targets)
{
	TArray<TWeakObjectPtr<AActor>> WeakTargets;
	for (const auto& Target : Targets)
	{
		if (Target)
		{
			WeakTargets.Add(Target);
		}
	}
	FGameplayAbilityTargetData_ActorArray* TargetDataPtr = new FGameplayAbilityTargetData_ActorArray();
	TargetDataPtr->SetActors(WeakTargets);
	
	// Make a handle and add the TargetData
	FGameplayAbilityTargetDataHandle TargetDataHandle;
	TargetDataHandle.Add(TargetDataPtr);
	
	FGameplayEventData Payload;
	Payload.Instigator = GetAvatarActorFromActorInfo();
	Payload.TargetData = TargetDataHandle;

	GetLyraAbilitySystemComponentFromActorInfo()->HandleGameplayEvent(ActivationTag, &Payload);
}

void UNeonGameplayAbility_Connect::HandleServerTargetData(const FGameplayAbilityTargetDataHandle& InData,
	FGameplayTag ApplicationTag)
{
	if (InData.Num() > 0)
	{
		if (auto* SingleHitData = static_cast<const FGameplayAbilityTargetData_SingleTargetHit*>(InData.Get(0)))
		{
			FVector ServerAimLocation = SingleHitData->HitResult.ImpactPoint;
			// ServerHandleAimHit(ServerAimLocation);
			// UE_LOG(LogTemp, Log, TEXT("Server Aim Location for Ability Connect: %s"), *ServerAimLocation.ToString());
			
			// 启动初始化扫描
			if (UNeonScanComponent* Component = GetOrInitScanComponent())
			{
				Component->InitTargetEnemies(ServerAimLocation);
			}
			// LaunchProjectiles(AbilityConfig->ConductConfig.ConductTriggerTag, ScanComponent->InitTargetEnemies(ServerAimLocation));
		}
	}
}

void UNeonGameplayAbility_Connect::OnTargetDataProcessed()
{
	// Clear any per-send client bookkeeping here if needed.
}

bool UNeonGameplayAbility_Connect::ValidateAbilityConfig()
{
	if (AbilityConfig)
	{
		return true;
	}

	K2_EndAbility();
	return false;
}

UNeonScanComponent* UNeonGameplayAbility_Connect::GetOrInitScanComponent()
{
	if (!ScanComponent)
	{
		ScanComponent = UNeonScanLibrary::GetScanComponent(GetAvatarActorFromActorInfo());
	}
	return ScanComponent;
}
