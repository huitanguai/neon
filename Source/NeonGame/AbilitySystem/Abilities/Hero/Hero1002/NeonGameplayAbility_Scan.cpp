// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/Abilities/Hero/Hero1002/NeonGameplayAbility_Scan.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_WaitForTargetsInViewport.h"
#include "Components/SkeletalMeshComponent.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"


UNeonGameplayAbility_Scan::UNeonGameplayAbility_Scan()
{
	if (AbilityConfig)
	{
		SkillCD = AbilityConfig->WeakScanSkillCD;
	}
	
}

void UNeonGameplayAbility_Scan::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                                const FGameplayEventData* TriggerEventData)
{
	CurrentLockedTargets.Empty();
	CurrentTargets.Empty();
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_Scan::EndAbility(const FGameplayAbilitySpecHandle Handle,
                                           const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                           bool bReplicateEndAbility, bool bWasCancelled)
{
	// ResetWeaknessMaterial();
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_Scan::AddWidgetToTarget_Implementation(AActor* Target)
{
}

void UNeonGameplayAbility_Scan::RemoveWidgetFromTarget_Implementation(AActor* Target)
{
}

void UNeonGameplayAbility_Scan::UpdateTargetWidgets(const TArray<AActor*>& TargetsToAdd, const TArray<AActor*>& TargetsToRemove)
{
	for (AActor* TargetActor : TargetsToAdd)
	{
		AddWidgetToTarget(TargetActor);
	}
	for (AActor* TargetActor : TargetsToRemove)
	{
		RemoveWidgetFromTarget(TargetActor);
	}
}

void UNeonGameplayAbility_Scan::UpdateTargetWeaknessMaterial(const TArray<AActor*>& TargetsToAdd,
	const TArray<AActor*>& TargetsToRemove)
{
	/*UpdateTargetWeaknessMaterial(TargetsToAdd, true);
	UpdateTargetWeaknessMaterial(TargetsToRemove, false);*/
}

void UNeonGameplayAbility_Scan::FindLockedTargetDifferences(const TArray<FTargetDistanceInfo>& NewTargets,
                                                            TArray<AActor*>& OutTargetsToAdd, TArray<AActor*>& OutTargetsToRemove)
{
	// Partial Sort
	TArray<FTargetDistanceInfo> SortedTargets;
	// UNeonBlueprintFunctionLibrary::GetTopN(NewTargets, MaxLockedTargets, SortedTargets);
	FindTargetDifferencesInternal(SortedTargets, CurrentLockedTargets, OutTargetsToAdd, OutTargetsToRemove);
}

void UNeonGameplayAbility_Scan::FindTargetDifferences(const TArray<FTargetDistanceInfo>& NewTargets,
                                                      TArray<AActor*>& OutTargetsToAdd, TArray<AActor*>& OutTargetsToRemove)
{
	FindTargetDifferencesInternal(NewTargets, CurrentTargets, OutTargetsToAdd, OutTargetsToRemove);
}

void UNeonGameplayAbility_Scan::LaunchProjectiles(FGameplayTag ActivationTag, const TArray<AActor*> Targets)
{
	TArray<TWeakObjectPtr<AActor>> WeakTargets;
	for (auto& Target : Targets)
	{
		WeakTargets.Add(Target);
	}
	FGameplayAbilityTargetData_ActorArray* TargetDataPtr = new FGameplayAbilityTargetData_ActorArray();
	TargetDataPtr->SetActors(WeakTargets);

	// 2. Make a handle and add the TargetData
	FGameplayAbilityTargetDataHandle TargetDataHandle;
	TargetDataHandle.Add(TargetDataPtr);
	
	FGameplayEventData Payload;
	// 专门记录一下
	Payload.EventMagnitude = bIsEmptyHandBefore;
	Payload.Instigator = GetAvatarActorFromActorInfo();
	Payload.TargetData = TargetDataHandle;
	// 这个数据是发射的导弹数目，8个！
	// if (AbilityConfig) Payload.EventMagnitude = AbilityConfig->HomingConfig.NumProjectiles;

	GetLyraAbilitySystemComponentFromActorInfo()->HandleGameplayEvent(ActivationTag, &Payload);
}

void UNeonGameplayAbility_Scan::FindTargetDifferencesInternal(const TArray<FTargetDistanceInfo>& NewTargets,
	TSet<TWeakObjectPtr<AActor>>& OldTargets, TArray<AActor*>& OutTargetsToAdd,
	TArray<AActor*>& OutTargetsToRemove)
{
	// TODO 检测时死亡
	OutTargetsToRemove.Empty();
	OutTargetsToAdd.Empty();
	
	TSet<AActor*> NewValidTargets;
	TSet<TWeakObjectPtr<AActor>> NewValidTargetsArray;
	for (const auto& Item : NewTargets) {
		if (Item.Target.IsValid()) {
			NewValidTargets.Add(Item.Target.Get());
			NewValidTargetsArray.Add(Item.Target);
		}
	}
	
	TSet<AActor*> CurrentValidTargets;
	for (const auto& Item : OldTargets) {
		if (Item.IsValid()) {
			CurrentValidTargets.Add(Item.Get());
		}
	}
	
	// Set operation
	OutTargetsToRemove = CurrentValidTargets.Difference(NewValidTargets).Array();
	OutTargetsToAdd = NewValidTargets.Difference(CurrentValidTargets).Array();

	OldTargets = NewValidTargetsArray;
}

void UNeonGameplayAbility_Scan::Debug()
{
	auto Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	//Character->GetMesh()->SetMaterialByName("Fernel_Material", 1);
	//Character->GetMesh()->SetOverlayMaterial()
}
