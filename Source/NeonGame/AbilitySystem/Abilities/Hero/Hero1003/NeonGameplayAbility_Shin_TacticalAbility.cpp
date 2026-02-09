// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_Shin_TacticalAbility.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemLog.h"
#include "LyraLogChannels.h"
#include "Abilities/Tasks/AbilityTask_WaitInputRelease.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "AbilitySystem/TargetData/NeonGameplayAbilityTargetData_TransformAndLocation.h"
#include "AI/Bot/NeonAIBotCharacterBase.h"
#include "Character/LyraCharacter.h"
#include "Engine/NetConnection.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"

void UNeonGameplayAbility_Shin_TacticalAbility::OnNotifyBeginTriggered()
{
	// 动画通知触发时才尝试生成诱饵
	if (!IsLocallyControlled())
	{
		GetAbilitySystemComponentFromActorInfo()->AbilityTargetDataSetDelegate(GetCurrentAbilitySpecHandle(), GetCurrentActivationInfo().GetActivationPredictionKey()).AddUObject(this, &ThisClass::OnSpawnTransformReplicatedCallback);
		GetAbilitySystemComponentFromActorInfo()->CallReplicatedTargetDataDelegatesIfSet(GetCurrentAbilitySpecHandle(), GetCurrentActivationInfo().GetActivationPredictionKey());
	}
}

bool UNeonGameplayAbility_Shin_TacticalAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		UE_LOG(LogNeonAbilitySystem, Warning, TEXT("=========激活诱饵技能失败"));
		return false;
	}
	return true;
}

void UNeonGameplayAbility_Shin_TacticalAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AbilitySystemComponent = GetLyraAbilitySystemComponentFromActorInfo();
	ActivatedTime = GetWorld()->GetTimeSeconds();
	
	if (IsLocallyControlled())
	{
		FScopedPredictionWindow	ScopedPrediction(AbilitySystemComponent, IsPredictingClient());
		FGameplayAbilityTargetDataHandle TargetDataHandle = FNeonGameplayAbilityTargetData_TransformAndLocation::MakeTargetDataHandle(BaitSpawnTransform, BaitTargetLocation);
		AbilitySystemComponent->CallServerSetReplicatedTargetData(GetCurrentAbilitySpecHandle(), GetCurrentActivationInfo().GetActivationPredictionKey(), TargetDataHandle, FGameplayTag(), AbilitySystemComponent->ScopedPredictionKey);
	}
	
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_Shin_TacticalAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// 诱饵生成失败, 不进入CD
	if (bWasCancelled)
	{
		ULyraGameplayAbility::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	}
	else // 诱饵技能正常结束, 进入CD
	{
		Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	}
}

void UNeonGameplayAbility_Shin_TacticalAbility::InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
	Super::InputPressed(Handle, ActorInfo, ActivationInfo);

	if (IsActive())
	{
		WaitInputReleaseAfterPress = UAbilityTask_WaitInputRelease::WaitInputRelease(this, false);
		WaitInputReleaseAfterPress->OnRelease.AddUniqueDynamic(this, &UNeonGameplayAbility_Shin_TacticalAbility::TryRemoteExplodeBait);
		WaitInputReleaseAfterPress->Activate();
	}
}

void UNeonGameplayAbility_Shin_TacticalAbility::SpawnBaitCharacter(const FTransform& SpawnTransform, const FVector& InTargetLocation)
{
	FActorSpawnParameters BaitCharacterSpawnParameters;
	// 需要一个Owner作网络通道, 否则属性无法复制, OnRep函数也不会被调用
	BaitCharacterSpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
	BaitCharacterSpawnParameters.Instigator = GetLyraCharacterFromActorInfo();
	BaitCharacterSpawnParameters.bDeferConstruction = true;
	BaitCharacter = GetWorld()->SpawnActor<ANeonAIBotCharacterBase>(BaitClass, SpawnTransform.GetLocation(), SpawnTransform.GetRotation().Rotator(), BaitCharacterSpawnParameters);
	
	if (BaitCharacter == nullptr)
	{
		// 生成诱饵失败, 结束技能
		UE_LOG(LogNeonAbilitySystem, Warning, TEXT("=========BaitCharacter spawned failed, SpawnTransform:%s"), *SpawnTransform.ToString());
		K2_CancelAbility();
		return;
	}
	
	BaitCharacter->FinishSpawning(SpawnTransform);
	OnBaitSpawnedSuccess();
	
	BaitStartMove(BaitCharacter, InTargetLocation);
	// 播放无人机动画
	PlayDroneFlyAnimMontage(BaitCharacter);
}

bool UNeonGameplayAbility_Shin_TacticalAbility::TryGetSpawnTransform() const
{
	// GA激活就获取诱饵生成的Transform, 然后发送到服务器
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	FScopedPredictionWindow ScopedPrediction(GetAbilitySystemComponentFromActorInfo(), IsPredictingClient());

	bool bIsGetSpawnTransformSuccess = false;
	BaitSpawnTransform = GetBaitSpawnTransform(bIsGetSpawnTransformSuccess);
	BaitTargetLocation = GetBaitTargetLocation();
	if (bIsGetSpawnTransformSuccess == false)
	{
		ASC->ServerSetReplicatedTargetDataCancelled(GetCurrentAbilitySpecHandle(), GetCurrentActivationInfo().GetActivationPredictionKey(), ASC->ScopedPredictionKey);
		return false;
	}

	return true;
}

void UNeonGameplayAbility_Shin_TacticalAbility::OnSpawnTransformReplicatedCallback(const FGameplayAbilityTargetDataHandle& TargetDataHandle, FGameplayTag Tag)
{
#if WITH_SERVER_CODE
	if (TargetDataHandle.Num() <= 0)
		return;

	if (FNeonGameplayAbilityTargetData_TransformAndLocation* TargetData = static_cast<FNeonGameplayAbilityTargetData_TransformAndLocation*>(TargetDataHandle.Data[0].Get()))
	{
		StartSpawnBaitLogic(TargetData->Transform, TargetData->TargetLocation);
	}

	AbilitySystemComponent->ConsumeClientReplicatedTargetData(GetCurrentAbilitySpecHandle(), GetCurrentActivationInfo().GetActivationPredictionKey());
#endif //WITH_SERVER_CODE
}
