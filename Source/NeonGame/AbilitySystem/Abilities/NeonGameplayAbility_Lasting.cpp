// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonGameplayAbility_Lasting.h"
#include "AbilitySystemComponent.h"
#include "Player/LyraPlayerController.h"
#include "Player/LyraPlayerState.h"

UNeonGameplayAbility_Lasting::UNeonGameplayAbility_Lasting(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bRechargeable = false;
	CooldownPolicy = CustomCooldown;
}

void UNeonGameplayAbility_Lasting::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);
	RegisterAbilityEndListener();
	TryRestoreActiveState();
}

void UNeonGameplayAbility_Lasting::OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	UnregisterAbilityEndListener();
	Super::OnRemoveAbility(ActorInfo, Spec);
}

void UNeonGameplayAbility_Lasting::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (bIsActivating)
	{
		// 如果Ability仍在激活中, 则C++侧的NativeActivateAbility和蓝图/AS的ActivateAbility不执行, 避免重复激活逻辑
		bHasBlueprintActivate = false;
		bHasBlueprintActivateFromEvent = false;
	}
	else
	{
		// 正常激活流程
		bHasBlueprintActivate = true;
		bHasBlueprintActivateFromEvent = true;
		NativeActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	}

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonGameplayAbility_Lasting::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	bIsActivating = false;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonGameplayAbility_Lasting::TryRestoreActiveState()
{
	if (!GetLyraPlayerControllerFromActorInfo() || !GetLyraPlayerControllerFromActorInfo()->GetLyraPlayerState()) return;
	if (!GetAbilitySystemComponentFromActorInfo_Ensured()) return;

	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo_Ensured();
	ALyraPlayerState* LyraPlayerState = GetLyraPlayerControllerFromActorInfo()->GetLyraPlayerState();
	TArray<FGameplayTag>& SavedActiveLastingAbilityTags = LyraPlayerState->GetSavedActiveLastingAbilityTags();
	FGameplayTag AbilityTag = GetAssetTags().First();
	// 查询该Ability是否处于激活状态
	if (!SavedActiveLastingAbilityTags.Contains(AbilityTag)) return;

	// 重新激活Ability
	bIsActivating = true;
	AbilitySystemComponent->TryActivateAbilityByClass(GetClass());
	// 从PlayerState中移除该Ability的激活状态记录
	LyraPlayerState->RemoveAndUnregisterListenerForSavedAbilities(AbilityTag);
}

void UNeonGameplayAbility_Lasting::RegisterAbilityEndListener()
{
	if (UGameplayMessageSubsystem::HasInstance(GetOwningActorFromActorInfo()))
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetOwningActorFromActorInfo());
		ListenerHandle = MessageSubsystem.RegisterListener(GetAssetTags().First(), this, &ThisClass::OnLastingAbilityEnded);
	}
}

void UNeonGameplayAbility_Lasting::UnregisterAbilityEndListener()
{
	if (UGameplayMessageSubsystem::HasInstance(GetOwningActorFromActorInfo()))
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetOwningActorFromActorInfo());
		MessageSubsystem.UnregisterListener(ListenerHandle);
	}
}

void UNeonGameplayAbility_Lasting::OnLastingAbilityEnded(FGameplayTag Channel, const FLyraInteractionDurationMessage& Message)
{
	// 该消息会在服务器广播, 需要检查是否是自己触发的Ability结束
	if (Message.Instigator != GetOwningActorFromActorInfo()) return;
	K2_CommitAbilityCooldown();
	K2_EndAbility();
}
