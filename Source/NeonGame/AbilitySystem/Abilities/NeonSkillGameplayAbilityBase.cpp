// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonSkillGameplayAbilityBase.h"
#include <angelscript.h>
#include "LyraLogChannels.h"
#include "Abilities/Tasks/AbilityTask_WaitInputPress.h"
#include "Abilities/Tasks/AbilityTask_WaitInputRelease.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/NeonAbilitySystemBlueprintLibrary.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AbilitySystem/GE/NeonGameplayEffect_Charge.h"
#include "AbilitySystem/GE/NeonGameplayEffect_Recharge.h"
#include "AbilitySystem/GE/NeonGameplayEffect_Cooldown.h"
#include "Blueprint/UserWidget.h"
#include "Character/LyraHealthComponent.h"
#include "Character/CharacterComponent/NeonInputBufferComponent.h"
#include "Common/NeonAbilityLogicHelperControllerComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Interaction/LyraInteractionDurationMessage.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Messages/NeonGameplayMessageStructType.h"
#include "Player/LyraPlayerState.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/NeonLogSetting.h"

UNeonSkillGameplayAbilityBase::UNeonSkillGameplayAbilityBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	UIReadyMessageTag = FGameplayTag::RequestGameplayTag(FName("Event.Skill.NotifyUIReady"));
}

void UNeonSkillGameplayAbilityBase::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (CooldownPolicy == StartCooldownOnActivation)
	{
		K2_CommitAbilityCooldown();
	}
	
	if (CostPolicy == ApplyCostOnActivation)
	{
		K2_CommitAbilityCost();
	}
	
	// 绑定按键释放事件
	WaitInputRelease = UAbilityTask_WaitInputRelease::WaitInputRelease(this, false);
	WaitInputRelease->OnRelease.AddUniqueDynamic(this, &ThisClass::WaitInputReleaseCallBack);
	WaitInputRelease->Activate();
	
	// 绑定按键按下事件
	WaitInputPress = UAbilityTask_WaitInputPress::WaitInputPress(this, false);
	WaitInputPress->OnPress.AddUniqueDynamic(this, &ThisClass::WaitInputPressCallBack);
	WaitInputPress->Activate();

	BroadcastActivationStateChanged(true);
	
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNeonSkillGameplayAbilityBase::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (CooldownPolicy == StartCooldownOnEndAbility)
	{
		K2_CommitAbilityCooldown();
	}
	
	if (CostPolicy == ApplyCostOnEndAbility)
	{
		K2_CommitAbilityCost();
	}

	BroadcastActivationStateChanged(false);
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UNeonSkillGameplayAbilityBase::CancelAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateCancelAbility)
{
	BroadcastActivationStateChanged(false);
	
	Super::CancelAbility(Handle, ActorInfo, ActivationInfo, bReplicateCancelAbility);
}

bool UNeonSkillGameplayAbilityBase::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
	// 先不要删，缓存暂时移到子类GA中了
	// // 1. 父类基础检查
	// if (Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	// {
	// 	return true;
	// }
	// // 2. 如果被阻挡，检查是否是因为我们定义的阻挡标签
	// if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid() && ActorInfo->AvatarActor.IsValid())
	// {
	// 	if (ActorInfo->AbilitySystemComponent->HasAnyMatchingGameplayTags(BufferingBlockedTags))
	// 	{
	// 		if (UNeonInputBufferComponent* NIBComp = ActorInfo->AvatarActor->FindComponentByClass<UNeonInputBufferComponent>())
	// 		{
	// 			// 【关键调用】把当前 Handle 传给角色去缓存，不需要优先级参数了
	// 			NIBComp->BufferAbilityInput(Handle);
	// 			NEON_UE_LOG(this, LogNeonCharacterAbility, Verbose, TEXT("Overwriting Input Buffer with ability: %s"), *GetName());
	// 		}
	// 	}
	// }
	// // 3. 返回 false，因为当前无法立即激活
	// return false;
}

void UNeonSkillGameplayAbilityBase::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	// 先调用Super, 否则CurrentActorInfo为空
	Super::OnGiveAbility(ActorInfo, Spec);
	InitAbilityConfig();
	// 重置状态初始化
	ResetAbilityState();
	RestoreAbilityStateFromPersistence();
	InitChargeState();
	BindNotifyAbilityFailedDelegate();
	BindCharacterLifeEvents();
	// 监听CD Tag移除事件
	RegisterCooldownTagRemoveEvent(ActorInfo);
}

void UNeonSkillGameplayAbilityBase::OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	ResetDelegateHandles();
	UnbindCharacterLifeEvents();
	UnregisterCooldownTagRemoveEvent(ActorInfo);
	Super::OnRemoveAbility(ActorInfo, Spec);
}

bool UNeonSkillGameplayAbilityBase::OnTick(float DeltaTime)
{
	return Super::OnTick(DeltaTime);
}

bool UNeonSkillGameplayAbilityBase::CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (UNeonAbilitySystemBlueprintLibrary::IsInfiniteCooldownAndChargesEnabled(GetLyraAbilitySystemComponentFromActorInfo()))
		return true;
	
	if (!bRechargeable)
		return Super::CheckCost(Handle, ActorInfo, OptionalRelevantTags);
	
	UE_LOG(LogNeonAbilitySystem, Warning, TEXT("技能 %s 当前充能次数 %d"), *this->GetName(), GetCurrentCharges());
	// 充能技能判断当前是否有充能次数
	return GetCurrentCharges() > 0;
}

void UNeonSkillGameplayAbilityBase::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (UNeonAbilitySystemBlueprintLibrary::IsInfiniteCooldownAndChargesEnabled(GetLyraAbilitySystemComponentFromActorInfo()))
		return;
	
	if (!bRechargeable)
	{
		Super::ApplyCost(Handle, ActorInfo, ActivationInfo);
		return;
	}
	
	if (!UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(GetAvatarActorFromActorInfo())) return;
	
	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo_Ensured();
	FActiveGameplayEffectHandle ChargeEffectHandle = GetChargeEffectHandle();
	if (ChargeEffectHandle.IsValid())
	{
		if (const FActiveGameplayEffect* ActiveChargeEffect = AbilitySystemComponent->GetActiveGameplayEffect(ChargeEffectHandle))
		{
			const FString ChargeEffectName = ActiveChargeEffect->Spec.Def.GetName();
			// 消耗充能层数
			const bool bApplyCost = AbilitySystemComponent->RemoveActiveGameplayEffect(ChargeEffectHandle, 1);
			if (bApplyCost) // 消耗充能次数后立即开始充能
			{
				StartRecharge(SkillCD);
			}
			else // ApplyCost失败
			{
				UE_LOG(LogNeonAbilitySystem, Error, TEXT("%s AppyCost %s Failed"), *ChargeEffectName, *this->GetName());	
			}
		}
	}
}

bool UNeonSkillGameplayAbilityBase::CheckCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	// 充能技能不受CD限制
	if (bRechargeable)
		return true;

	if (UNeonAbilitySystemBlueprintLibrary::IsInfiniteCooldownAndChargesEnabled(GetLyraAbilitySystemComponentFromActorInfo()))
		return true;
	
	return Super::CheckCooldown(Handle, ActorInfo, OptionalRelevantTags);
}

void UNeonSkillGameplayAbilityBase::ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	InternalApplyCooldown(Handle, ActorInfo, ActivationInfo, SkillCD);
	BroadcastStartCooldownDuration(SkillCD);
}

FActiveGameplayEffectHandle UNeonSkillGameplayAbilityBase::InternalApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, float CooldownDuration) const
{
	// 充能技能不走冷却
	if (bRechargeable)
		return FActiveGameplayEffectHandle();
	
	// 无限CD
	if (UNeonAbilitySystemBlueprintLibrary::IsInfiniteCooldownAndChargesEnabled(GetLyraAbilitySystemComponentFromActorInfo()))
		return FActiveGameplayEffectHandle();

	if (HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
	{
		// 通过GESpec使技能冷却
		FGameplayEffectSpecHandle CooldownSpecHandle = MakeOutgoingGameplayEffectSpec(Handle, ActorInfo, ActivationInfo, UNeonGameplayEffect_Cooldown::StaticClass(), 1.f);
		if (CooldownSpecHandle.IsValid())
		{
			CooldownSpecHandle.Data->SetStackCount(1);
			CooldownSpecHandle.Data->DynamicGrantedTags.AppendTags(GetCooldownTags() == nullptr ? FGameplayTagContainer() : *GetCooldownTags());
			CooldownSpecHandle.Data->AppendDynamicAssetTags(GetCooldownTags() == nullptr ? FGameplayTagContainer() : *GetCooldownTags());
			CooldownSpecHandle.Data->SetDuration(CooldownDuration, true);
 
			CooldownEffectHandle = ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, CooldownSpecHandle);
			return CooldownEffectHandle;
		}
	}

	return FActiveGameplayEffectHandle();
}

void UNeonSkillGameplayAbilityBase::BroadcastActivationStateChanged(bool bInIsActive)
{
	if (UGameplayMessageSubsystem::HasInstance(GetAvatarActorFromActorInfo()))
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetAvatarActorFromActorInfo());
		FNeonMessageWithBool EventData;
		EventData.Instigator = GetAvatarActorFromActorInfo();
		EventData.bFlag = bInIsActive;
		MessageSubsystem.BroadcastMessage(ActivationMessageTag, EventData);
	}
}

void UNeonSkillGameplayAbilityBase::RegisterCooldownTagRemoveEvent(const FGameplayAbilityActorInfo* ActorInfo)
{
	if (GetAssetTags().Num() > 0 && ActorInfo && !ActorInfo->AbilitySystemComponent->RegisterGameplayTagEvent(GetAssetTags().GetByIndex(0), EGameplayTagEventType::NewOrRemoved).IsBound())
	{
		ActorInfo->AbilitySystemComponent->RegisterGameplayTagEvent(GetAssetTags().GetByIndex(0), EGameplayTagEventType::NewOrRemoved).AddUObject(this, &UNeonSkillGameplayAbilityBase::OnCooldownTagNewOrRemovedCallback);
	}
}

void UNeonSkillGameplayAbilityBase::UnregisterCooldownTagRemoveEvent(const FGameplayAbilityActorInfo* ActorInfo)
{
	if (GetAssetTags().Num() > 0 && ActorInfo)
	{
		ActorInfo->AbilitySystemComponent->RegisterGameplayTagEvent(GetAssetTags().GetByIndex(0), EGameplayTagEventType::NewOrRemoved).RemoveAll(this);
	}
}

void UNeonSkillGameplayAbilityBase::InitChargeState()
{
	if (bRechargeable && ChargeEffectClass)
	{
		// 进入游戏的第一次初始化, 此时充能次数为InitialCharges < MaxCharges, 需要开始充能
		if (!bHasRestoredChargeState)
		{
			// 注册UI准备就绪监听器
			if (UGameplayMessageSubsystem::HasInstance(GetAvatarActorFromActorInfo()))
			{
				UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetAvatarActorFromActorInfo());
				ListenUIReadyHandle = MessageSubsystem.RegisterListener(
					UIReadyMessageTag,
					this,
					&ThisClass::HandleUIReadyEvent
				);
			}

			InitChargeSystem(InitialCharges, SkillCD, 0.f);
		}
	}
}

void UNeonSkillGameplayAbilityBase::InitChargeSystem(int32 CurrentCharges, float RechargeDuration, float ElapsedTime)
{
	// GE只在服务器应用
	if (UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(GetAvatarActorFromActorInfo()))
	{
		InitChargeTracking(CurrentCharges);
	}

	// 如果当前充能次数小于最大充能次数, 则开始充能
	if (CurrentCharges < MaxCharges)
	{
		StartRecharge(RechargeDuration, ElapsedTime);
	}
}

void UNeonSkillGameplayAbilityBase::HandleUIReadyEvent(FGameplayTag MessageTag, const FLyraVerbMessage& VerbMessage)
{
	if (MessageTag.MatchesTagExact(UIReadyMessageTag) && VerbMessage.Verb.MatchesTagExact(ChargeChangedMessageTag))
	{
		int32 CurrentCharges = GetCurrentCharges();
		// 通知UI当前充能次数
		if (CurrentCharges >= 0)
		{
			OnChargeCountChanged(CurrentCharges);
		}
		
		// 通知UI恢复充能时间
		FActiveGameplayEffectHandle RechargeEffectHandle = GetRechargeEffectHandle();
		if (RechargeEffectHandle.IsValid()) 
		{
			const FActiveGameplayEffect* ActiveReChargeEffect = GetLyraAbilitySystemComponentFromActorInfo()->GetActiveGameplayEffect(RechargeEffectHandle);
			if (!ActiveReChargeEffect) return;
		
			const float Duration = ActiveReChargeEffect->Spec.GetDuration();
			const float RemainingTime = ActiveReChargeEffect->GetTimeRemaining(GetWorld()->GetTimeSeconds());
			OnRechargeStarted(Duration, Duration - RemainingTime);
		}
	}
}

void UNeonSkillGameplayAbilityBase::InitChargeTracking(int32 CurrentCharges) const
{
	ListenForChargeEffectAdded();
	// 通过GE StackCount实现充能次数
	UpdateCurrentChargesFromGE(CurrentCharges);
	ListenForChargeEffectChangeAndRemoved();
}

void UNeonSkillGameplayAbilityBase::ResetAbilityState()
{
	bHasRestoredChargeState = false;
}

void UNeonSkillGameplayAbilityBase::RestoreAbilityStateFromPersistence()
{
	if (!GetLyraPlayerControllerFromActorInfo() || !GetLyraPlayerControllerFromActorInfo()->GetLyraPlayerState()) return;
	
	ALyraPlayerState* LyraPlayerState = GetLyraPlayerControllerFromActorInfo()->GetLyraPlayerState();
	const TArray<FNeonHeroSkillCooldownAndChargeData>& AllSkillDatas = LyraPlayerState->GetHeroSkillCooldownAndChargeData();
	if (AllSkillDatas.IsEmpty()) return;

	TArray<FNeonHeroSkillCooldownAndChargeData> CurSkillDatas = AllSkillDatas.FilterByPredicate([this](const FNeonHeroSkillCooldownAndChargeData& Data)
	{
		return Data.AbilityTag == GetAbilityTags().First();
	});

	if (CurSkillDatas.IsEmpty()) return;
	// 按优先级排序, ChargeData优先级高于RechargeData
	CurSkillDatas.Sort([this](const FNeonHeroSkillCooldownAndChargeData& A, const FNeonHeroSkillCooldownAndChargeData& B)
	{
		return A.Priority < B.Priority;
	});

	int32 NewChargeCount = 0;
	float RemainingTime = 0.f;
	for (FNeonHeroSkillCooldownAndChargeData& SkillData : CurSkillDatas)
	{
		if (SkillData.bIsCooldownData && !SkillData.bIsChargeData)
		{
			const float Duration = SkillData.CooldownDuration;
			const float CurrentTimeSeconds = GetWorld()->GetTimeSeconds();
			const float FinishTimeStamp = SkillData.StartServerWorldTimeStamp + Duration;
			RemainingTime = FMath::Max(0.f, FinishTimeStamp - CurrentTimeSeconds);
			if (RemainingTime > 0)
			{
				// Server 应用GE并且修正GE开始时间
				if (UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(GetAvatarActorFromActorInfo()))
				{
					// 重新应用冷却GE, 但是这里不直接使用RemainingTime, 这会导致GE的Duration变为RemainingTime, 而我们期望的是GE的Duration为SkillCD
					InternalApplyCooldown(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), SkillCD);
					// 这里需要传入负值修改GE的开始时间 达到CD转到剩余时间的效果
					GetLyraAbilitySystemComponentFromActorInfo()->ModifyActiveEffectStartTime(CooldownEffectHandle, -(SkillCD - RemainingTime));
				}
				else if (UNeonBlueprintFunctionLibrary::IsClientOrStandalone(this))
				{
					// 本来复活不需要重新刷新UI, 只调用InternalApplyCooldown就行, 因为UI的Tick会自动刷新, 它是根据GE的Duration和StartTime来计算剩余时间的, 死亡复活并不会改变GE的StartTime和Duration
					// 但是考虑到例如死亡过程中CD减半的情况, 这里还是需要刷新UI
					BroadcastStartCooldownDuration(SkillCD, SkillCD - RemainingTime);
				}
			}
			continue;
		}
		
		if (SkillData.bIsChargeData && !SkillData.bIsCooldownData)
		{
			// 累加保存的层数
			bHasRestoredChargeState = true;
			NewChargeCount = FMath::Min(SkillData.ChargeStackCount + NewChargeCount, MaxCharges);
			continue;
		}

		if (SkillData.bIsChargeData && SkillData.bIsCooldownData)
		{
			bHasRestoredChargeState = true;
			int32 RechargeChargeCount;
			CalculateChargeStateFromTimestamp(SkillData.StartServerWorldTimeStamp, GetWorld()->GetTimeSeconds(), SkillCD, RemainingTime, RechargeChargeCount);
			NewChargeCount = FMath::Min(RechargeChargeCount + NewChargeCount, MaxCharges);
		}
	}
	
	// ServerOnly
	if (UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(this))
	{
		if (bHasRestoredChargeState)
		{
			// 应用充能恢复GE以及充能次数GE SkillCD - RemainingTime = 已经恢复的充能时间
			InitChargeSystem(NewChargeCount, SkillCD, SkillCD - RemainingTime);
		}
	}
}

void UNeonSkillGameplayAbilityBase::CalculateChargeStateFromTimestamp(float StartTimeStamp, float CurrentTime, float InSkillCD, float& OutRemainingTime, int32& OutRechargeCount)
{
	// 初始化输出
	OutRemainingTime = 0.f;
	OutRechargeCount = 0;

	// 安全检查：防止除零错误，或者时间倒流
	if (CurrentTime < StartTimeStamp)
	{
		// 如果走到这里，通常意味着数据有误，为了安全起见认为没有恢复，且不需要继续恢复
		return;
	}

	// 计算从开始到现在总共流逝了多少时间
	const float TotalElapsedTime = CurrentTime - StartTimeStamp;

	// 计算这段时间里包含了多少个完整的冷却周期 (向下取整)
	// 例如：流逝了 12.5秒, CD是5秒, 12.5 / 5 = 2.5 -> 完整恢复了 2 次。
	OutRechargeCount = FMath::FloorToInt(TotalElapsedTime / InSkillCD);

	// 计算当前正在进行的这一轮充能已经过了多久 (取余数)
	// 例如：12.5 对 5 取余 = 2.5秒 说明当前这一轮已经走了 2.5秒。
	const float TimeIntoCurrentCycle = FMath::Fmod(TotalElapsedTime, InSkillCD);
	OutRemainingTime = InSkillCD - TimeIntoCurrentCycle;
}

void UNeonSkillGameplayAbilityBase::StartRecharge(float RechargeDuration, float ElapsedTime) const
{
	// 不是充能技能/在充能中/充能次数已满/无限充能次数 直接返回
	if (!bRechargeable || IsRecharging() || HasReachedMaxCharges() || UNeonAbilitySystemBlueprintLibrary::IsInfiniteCooldownAndChargesEnabled(GetLyraAbilitySystemComponentFromActorInfo()))
		return;
	
	if (UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(this))
	{
		// 应用充能恢复GE
		ApplyRechargeEffect(SkillCD - ElapsedTime);
		// 监听充能恢复GE移除回调
		ListenForRechargeEnded();
	}
	// 广播充能恢复UI
	OnRechargeStarted(RechargeDuration, ElapsedTime);
}

void UNeonSkillGameplayAbilityBase::ApplyRechargeEffect(float RechargeDuration) const
{
	if (UNeonBlueprintFunctionLibrary::IsClient(this)) return;
	
	if (const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo_Ensured())
	{
		FGameplayEffectContextHandle EffectContext = MakeEffectContext(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo());			

		FGameplayEffectSpecHandle RechargeSpecHandle = AbilitySystemComponent->MakeOutgoingSpec(UNeonGameplayEffect_Recharge::StaticClass(), 1, EffectContext);
		RechargeSpecHandle.Data->SetStackCount(1);
		RechargeSpecHandle.Data->AppendDynamicAssetTags(GetCooldownTags() == nullptr ? FGameplayTagContainer() : *GetCooldownTags());
		RechargeSpecHandle.Data->SetDuration(RechargeDuration, true);
		ApplyGameplayEffectSpecToOwner(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), RechargeSpecHandle);
	}
}

void UNeonSkillGameplayAbilityBase::ListenForRechargeEnded() const
{
	// ServerOnly
	if (!UNeonBlueprintFunctionLibrary::IsDedicatedServerOrStandalone(GetAvatarActorFromActorInfo())) return;
	// 充能技能需要绑定RechargeGE的EffectRemoved回调
	if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo_Ensured())
	{
		FActiveGameplayEffectHandle RechargeEffectHandle = GetRechargeEffectHandle();
		if (RechargeEffectHandle.IsValid())
		{
			FOnActiveGameplayEffectRemoved_Info* RechargeRemovedDelegate = AbilitySystemComponent->OnGameplayEffectRemoved_InfoDelegate(RechargeEffectHandle);
			// 这避免触发多次回调
			if (RechargeRemovedDelegate && !RechargeRemovedDelegate->IsBound())
			{
				RechargeRemovedDelegate->AddUObject(this, &ThisClass::OnRechargeEffectRemoved);
			}
		}
	}
}

void UNeonSkillGameplayAbilityBase::OnRechargeEffectRemoved(const FGameplayEffectRemovalInfo& GameplayEffectRemovalInfo) const
{
	if (GameplayEffectRemovalInfo.ActiveEffect)
	{
		RestoreCharge();
		const FString ChargeEffectName = GameplayEffectRemovalInfo.ActiveEffect->Spec.Def.GetName();
		UE_LOG(LogNeonAbilitySystem, Log, TEXT("%s Removed"), *ChargeEffectName);
	}
}

void UNeonSkillGameplayAbilityBase::RestoreCharge(const int32 RestoreCount) const
{
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo_Ensured();
	const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
	if (!AbilitySystemComponent || !NeonGameplayGlobalGameSetting)
		return;
	
	// 恢复充能次数
	InitChargeTracking(RestoreCount);
	
	// 若充能次数未满则需要继续充能
	if (!HasReachedMaxCharges())
	{
		// ChargeGE 移除(无充能次数)/充能次数未满则需要重新充能
		StartRecharge(SkillCD);
	}
}

bool UNeonSkillGameplayAbilityBase::HasReachedMaxCharges() const
{
	const int32 CurrentCharges = GetCurrentCharges();
	return CurrentCharges >= MaxCharges;
}

void UNeonSkillGameplayAbilityBase::ListenForChargeEffectAdded() const
{
	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo_Ensured();
	if (!AbilitySystemComponent->OnActiveGameplayEffectAddedDelegateToSelf.IsBound())
	{
		AbilitySystemComponent->OnActiveGameplayEffectAddedDelegateToSelf.AddUObject(this, &ThisClass::OnChargeEffectAdded);
	}
}

void UNeonSkillGameplayAbilityBase::UpdateCurrentChargesFromGE(const int32 NewCharges) const
{
	if (!ChargeEffectClass) return;
	if (const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo_Ensured())
	{
		// 通过GE StackCount实现充能次数
		UGameplayEffect* GameplayEffect = ChargeEffectClass->GetDefaultObject<UGameplayEffect>();
		GameplayEffect->StackLimitCount = MaxCharges;

		FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();			
		EffectContext.AddSourceObject(GetAvatarActorFromActorInfo());
			
		FGameplayEffectSpec* EffectSpec = new FGameplayEffectSpec(GameplayEffect, EffectContext, 1);
		EffectSpec->SetStackCount(NewCharges);
		EffectSpec->AppendDynamicAssetTags(GetCooldownTags() == nullptr ? FGameplayTagContainer() : *GetCooldownTags());

		const FGameplayEffectSpecHandle SpecHandle = FGameplayEffectSpecHandle(EffectSpec);
		ApplyGameplayEffectSpecToOwner(GetCurrentAbilitySpecHandle(), CurrentActorInfo, CurrentActivationInfo, SpecHandle);
	}
}

void UNeonSkillGameplayAbilityBase::ListenForChargeEffectChangeAndRemoved() const
{
	FActiveGameplayEffectHandle ChargeEffectHandle = GetChargeEffectHandle();
	if (!ChargeEffectHandle.IsValid())
	{
		UE_LOG(LogNeonAbilitySystem, Error, TEXT("%s ChargeCountEffectHandle is Invalid"), *GetName());
		return;
	}

	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo_Ensured();
	FOnActiveGameplayEffectRemoved_Info* ChargeEffectRemovedDelegate = AbilitySystemComponent->OnGameplayEffectRemoved_InfoDelegate(ChargeEffectHandle);
	FOnActiveGameplayEffectStackChange* ChargeStackChangeDelegate = AbilitySystemComponent->OnGameplayEffectStackChangeDelegate(ChargeEffectHandle);
	// 绑定StackChange以及EffectRemoved回调用于充能次数改变通知
	if (ChargeEffectRemovedDelegate && !ChargeEffectRemovedDelegate->IsBound())
	{
		ChargeEffectRemovedDelegate->AddUObject(this, &ThisClass::OnChargeEffectRemoved);
	}
	if (ChargeStackChangeDelegate && !ChargeStackChangeDelegate->IsBound())
	{
		ChargeStackChangeDelegate->AddUObject(this, &ThisClass::OnChargeStackChange);
	}
}

void UNeonSkillGameplayAbilityBase::OnChargeEffectAdded(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayEffectSpec& GameplayEffectSpec, FActiveGameplayEffectHandle ActiveGameplayEffectHandle) const
{
	FGameplayTagContainer EffectAssetTags;
	GameplayEffectSpec.GetAllAssetTags(EffectAssetTags);
	
	if (EffectAssetTags.IsEmpty()) return;
	
	const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
	if (!NeonGameplayGlobalGameSetting) return;
	
	FGameplayTagContainer ChargeEffectTagContainer;
	ChargeEffectTagContainer.AddTag(NeonGameplayGlobalGameSetting->EffectTag_Charge);
	ChargeEffectTagContainer.AppendTags(GetCooldownTags() == nullptr ? FGameplayTagContainer() : *GetCooldownTags());
	
	if (!EffectAssetTags.HasAll(ChargeEffectTagContainer)) return;
	
	OnChargeCountChanged(GameplayEffectSpec.GetStackCount());
}

void UNeonSkillGameplayAbilityBase::OnChargeEffectRemoved(const FGameplayEffectRemovalInfo& GameplayEffectRemovalInfo) const
{
	OnChargeCountChanged(0);
}

void UNeonSkillGameplayAbilityBase::OnChargeStackChange(FActiveGameplayEffectHandle ActiveGameplayEffectHandle, int NewStackCount, int PreviousStackCount) const
{
	OnChargeCountChanged(NewStackCount);
}

void UNeonSkillGameplayAbilityBase::OnChargeCountChanged(const int32 NewCharges) const
{
	UNeonAbilityLogicHelperControllerComponent* AbilityLogicHelperComponent = UNeonAbilityLogicHelperControllerComponent::FindNeonAbilityLogicHelperControllerComponent(GetAvatarActorFromActorInfo());
	if (AbilityLogicHelperComponent)
	{
		AbilityLogicHelperComponent->BroadcastChargeCountChange(ChargeChangedMessageTag, NewCharges);
	}
}

void UNeonSkillGameplayAbilityBase::OnRechargeStarted(float RechargeDuration, float ElapsedTime) const
{
	// 充能恢复事件(UI监听)
	UNeonAbilityLogicHelperControllerComponent* AbilityLogicHelperComponent = UNeonAbilityLogicHelperControllerComponent::FindNeonAbilityLogicHelperControllerComponent(GetAvatarActorFromActorInfo());
	if (AbilityLogicHelperComponent)
	{
		AbilityLogicHelperComponent->BroadcastRechargeDuration(DurationMessageTag, RechargeDuration, ElapsedTime);
	}
}

bool UNeonSkillGameplayAbilityBase::IsRecharging() const 
{
	FActiveGameplayEffectHandle RechargeEffectHandle = GetRechargeEffectHandle();
	return RechargeEffectHandle.IsValid();
}

FActiveGameplayEffectHandle UNeonSkillGameplayAbilityBase::GetChargeEffectHandle() const
{
	const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
	if (!NeonGameplayGlobalGameSetting) return FActiveGameplayEffectHandle();
	return GetActiveGameplayEffectHandleWithTag(NeonGameplayGlobalGameSetting->EffectTag_Charge);
}

FActiveGameplayEffectHandle UNeonSkillGameplayAbilityBase::GetRechargeEffectHandle() const
{
	const UNeonGameplayGlobalGameSetting* NeonGameplayGlobalGameSetting = GetDefault<UNeonGameplayGlobalGameSetting>(UNeonGameplayGlobalGameSetting::StaticClass());
	if (!NeonGameplayGlobalGameSetting) return FActiveGameplayEffectHandle();
	return GetActiveGameplayEffectHandleWithTag(NeonGameplayGlobalGameSetting->EffectTag_Recharge);
}

FActiveGameplayEffectHandle UNeonSkillGameplayAbilityBase::GetActiveGameplayEffectHandleWithTag(FGameplayTag InEffectTag) const
{
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo_Ensured();
	if (!AbilitySystemComponent) FActiveGameplayEffectHandle();

	FGameplayTagContainer EffectTags;
	EffectTags.AddTag(InEffectTag);
	EffectTags.AppendTags(GetCooldownTags() == nullptr ? FGameplayTagContainer() : *GetCooldownTags());
	
	TArray<FActiveGameplayEffectHandle> ActiveGameplayEffectHandles = AbilitySystemComponent->GetActiveEffectsWithAllTags(EffectTags);
	return ActiveGameplayEffectHandles.IsEmpty() ? FActiveGameplayEffectHandle() : ActiveGameplayEffectHandles[0];
}

int32 UNeonSkillGameplayAbilityBase::GetCurrentCharges() const
{
	// 充能技能判断当前是否有充能次数
	if (const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo_Ensured())
	{
		FActiveGameplayEffectHandle ActiveChargeEffectHandle = GetChargeEffectHandle();
		if (ActiveChargeEffectHandle.IsValid())
		{
			const FActiveGameplayEffect* ChargeActiveEffect = AbilitySystemComponent->GetActiveGameplayEffect(ActiveChargeEffectHandle);
			if (ChargeActiveEffect)
			{
				return ChargeActiveEffect->Spec.GetStackCount();
			}
		}
	}
	return -1;
}

UAnimInstance* UNeonSkillGameplayAbilityBase::GetAnimInstanceFromActorInfo() const
{
	if (!ensure(CurrentActorInfo))
	{
		return nullptr;
	}

	// Check the self animation instance is valid, we return the result
	if (CurrentActorInfo->AnimInstance.IsValid())
	{
		return CurrentActorInfo->AnimInstance.Get();
	}

	// Check the ability system component is valid
	UAbilitySystemComponent* theAbilityComponent = GetAbilitySystemComponentFromActorInfo_Ensured();
	if (theAbilityComponent == nullptr)
	{
		return nullptr;
	}

	// Return owner cached reference
	return theAbilityComponent->AbilityActorInfo.IsValid() ? theAbilityComponent->AbilityActorInfo->GetAnimInstance() : nullptr;
}

void UNeonSkillGameplayAbilityBase::OnCooldownTagNewOrRemovedCallback(const FGameplayTag InTag, int32 NewCount)
{
	// remove
	if (NewCount == 0)
	{
		OnAbilityCDReady();
		if (!CooldownEndMontage) return;
		const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();

		if (ActorInfo && ActorInfo->OwnerActor.IsValid())
		{
			auto MontageTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
				const_cast<UNeonSkillGameplayAbilityBase*>(this),
				"CooldownEnd",
				CooldownEndMontage,
				FGameplayTagContainer(),
				1,
				NAME_None,
				false
			);

			if (MontageTask)
			{
				MontageTask->ReadyForActivation();
			}
		}
	}
}

void UNeonSkillGameplayAbilityBase::ResetDelegateHandles()
{
	UAbilitySystemComponent* AbilitySystemComponent = GetLyraAbilitySystemComponentFromActorInfo();
	if (AbilitySystemComponent && AbilitySystemComponent->AbilityFailedCallbacks.IsBound())
	{
		AbilitySystemComponent->AbilityFailedCallbacks.Remove(NotifyAbilityFailedDelegateHandle);
	}
	
	ListenUIReadyHandle.Unregister();
}

const FGameplayTagContainer* UNeonSkillGameplayAbilityBase::GetCooldownTags() const
{
	UGameplayEffect* CDGE = GetCooldownGameplayEffect();
	if (CDGE)
	{
		UE_LOG(LogNeonAbilitySystem, Warning, TEXT("NeonGameplayAbility don't need Cooldown Effect"));
	}

	if (GetAssetTags().IsEmpty())
	{
		UE_LOG(LogNeonAbilitySystem, Warning, TEXT("NeonGameplayAbility cooldown need AssetTags"));
	}

	return &GetAssetTags();
}

void UNeonSkillGameplayAbilityBase::WaitInputReleaseCallBack(float TimeHeld)
{
	if (CooldownPolicy == StartCooldownWhenInputRelease)
	{
		K2_CommitAbilityCooldown();
	}
	
	if (CostPolicy == ApplyCostWhenInputRelease)
	{
		K2_CommitAbilityCost();
	}

	K2_WaitInputReleaseCallBack(TimeHeld);
}

void UNeonSkillGameplayAbilityBase::WaitInputPressCallBack(float TimeWaited)
{
	K2_WaitInputPressCallBack(TimeWaited);
	
	// 每次按键之后再次绑定按键事件，保证技能持续监听按键输入
	WaitInputPress = UAbilityTask_WaitInputPress::WaitInputPress(this, false);
	WaitInputPress->OnPress.AddUniqueDynamic(this, &ThisClass::WaitInputPressCallBack);
	WaitInputPress->Activate();
}

void UNeonSkillGameplayAbilityBase::BroadcastStartCooldownDuration_Implementation(float CooldownDuration, float ElapsedTime) const
{
	if (bRechargeable)
		return;

	// 无限CD
	if (UNeonAbilitySystemBlueprintLibrary::IsInfiniteCooldownAndChargesEnabled(GetLyraAbilitySystemComponentFromActorInfo()))
		return;
	
	if (IsLocallyControlled())
	{
		if (DurationMessageTag.IsValid() && UGameplayMessageSubsystem::HasInstance(GetOwningActorFromActorInfo()))
		{
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetOwningActorFromActorInfo());
			// 冷却事件(UI监听)
			FLyraInteractionDurationMessage DurationMessage;
			DurationMessage.Instigator = GetOwningActorFromActorInfo();
			DurationMessage.Duration = CooldownDuration;
			DurationMessage.ElapsedTime = ElapsedTime;
			MessageSubsystem.BroadcastMessage(DurationMessageTag, DurationMessage);
		}
	}
}

void UNeonSkillGameplayAbilityBase::BroadcastClearCooldownDuration_Implementation()
{
	if (IsLocallyControlled())
	{
		if (UGameplayMessageSubsystem::HasInstance(GetOwningActorFromActorInfo()))
		{
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetOwningActorFromActorInfo());
			FLyraInteractionDurationMessage DurationMessage;
			DurationMessage.Instigator = GetOwningActorFromActorInfo();
			DurationMessage.Duration = 0.f;
			MessageSubsystem.BroadcastMessage(DurationMessageTag, DurationMessage);
		}
	}
}

void UNeonSkillGameplayAbilityBase::OnAbilityFailedCallback(const UGameplayAbility* Ability, const FGameplayTagContainer& GameplayTags)
{
	// 该技能激活失败
	if (Ability == this)
	{
		NotifyAbilityActivateFailed(GameplayTags);
	}
}

void UNeonSkillGameplayAbilityBase::BindNotifyAbilityFailedDelegate()
{
	if (UAbilitySystemComponent* AbilitySystemComponent = GetLyraAbilitySystemComponentFromActorInfo())
	{
		NotifyAbilityFailedDelegateHandle = AbilitySystemComponent->AbilityFailedCallbacks.AddUObject(this, &ThisClass::OnAbilityFailedCallback);
	}
}

void UNeonSkillGameplayAbilityBase::BindCharacterLifeEvents()
{
	if (ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo())
	{
		if (ULyraHealthComponent* HealthComponent = LyraCharacter->GetHealthComponent())
		{
			HealthComponent->OnDeathStarted.AddDynamic(this, &ThisClass::OnDeathStartedEvent);
			HealthComponent->OnDeathFinished.AddDynamic(this, &ThisClass::OnDeathFinishedEvent);
		}
		
		if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
		{
			if (UGameplayMessageSubsystem::HasInstance(GetOwningActorFromActorInfo()))
			{
				CharacterRespawnListenerHandle = UGameplayMessageSubsystem::Get(this).RegisterListener(
					GlobalTags->EventTag_Respawn_Complete,
					this,
					&ThisClass::OnCharacterRespawn
				);
			}
		}
	}
}

void UNeonSkillGameplayAbilityBase::UnbindCharacterLifeEvents()
{
	if (ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo())
	{
		if (ULyraHealthComponent* HealthComponent = LyraCharacter->GetHealthComponent())
		{
			HealthComponent->OnDeathStarted.RemoveDynamic(this, &ThisClass::OnDeathStartedEvent);
			HealthComponent->OnDeathFinished.RemoveDynamic(this, &ThisClass::OnDeathStartedEvent);
		}
		
		if (const UNeonGameplayGlobalGameSetting* GlobalTags = GetDefault<UNeonGameplayGlobalGameSetting>())
		{
			if (UGameplayMessageSubsystem::HasInstance(GetOwningActorFromActorInfo()))
			{
				UGameplayMessageSubsystem::Get(this).UnregisterListener(CharacterRespawnListenerHandle);
			}
		}
	}
}

void UNeonSkillGameplayAbilityBase::OnDeathStartedEvent(AActor* OwningActor)
{
	K2_OnDeathStartedEvent(OwningActor);
}

void UNeonSkillGameplayAbilityBase::OnDeathFinishedEvent(AActor* OwningActor)
{
	K2_OnDeathFinishedEvent(OwningActor);
}

void UNeonSkillGameplayAbilityBase::OnCharacterRespawn(FGameplayTag MessageTag, const FLyraVerbMessage& Message)
{
	if (Message.Instigator == GetAvatarActorFromActorInfo())
	{
		K2_OnCharacterRespawn(MessageTag, Message);
	}
}

#pragma region CameraEffect
void UNeonSkillGameplayAbilityBase::InitCameraMode(TArray<FCameraType> CurveArray, TSubclassOf<UNeonCameraMode> CameraModeClass)
{
	if(!HasAuthority(&CurrentActivationInfo))
	{
		// 统计 CurveMap 中所有元素数量并填充 CameraEffectDataBase
		int32 Nums = 0;
		for (auto CurvePair : CurveArray)
		{
			Nums += CurvePair.CurveMap.Num();
		}
		if (Nums <= 0)
		{
			return;
		}
		CameraEffectDataBase.SetNum(Nums);
		// 逐个填充 CameraEffectDataBase，保留索引
		int32 Index = 0;
		// 外层 map id，从 0 开始
		int32 MapId = 0;
		for (auto CurvePair : CurveArray)
		{
			for (auto Pair : CurvePair.CurveMap)
			{
				// 创建/赋值 CameraModeInstance
				FCameraShakeDataBase TempData = CameraEffectDataBase[Index];
				TempData.CameraModeInstance = UNeonBlueprintFunctionLibrary::GetOrCreateCameraModeInstance(this, CameraModeClass, GetLyraCharacterFromActorInfo());
				TempData.Stamp = 0.f;
				TempData.TimerHandle = FTimerHandle();
				// Pair.GetValue() 返回曲线对象
				TempData.Curve = Pair.Value;
				// Pair.GetKey() 返回 key（尝试直接赋值，若类型不匹配请按实际类型转换）
				TempData.EffectType = Pair.Key;
				// 标记来源 map id，方便后续按所属 map 管理或筛选
				TempData.SourceMapId = MapId;
				CameraEffectDataBase[Index] = TempData;
				Index++;
			}
			MapId++;
		}
	}
}

void UNeonSkillGameplayAbilityBase::ActivateCameraShakeByMapId(int32 MapId)
{
	if(HasAuthority(&CurrentActivationInfo)) return; 
    for (int32 i = 0; i < CameraEffectDataBase.Num(); ++i)
    {
        if (CameraEffectDataBase[i].SourceMapId != MapId) continue;
        // 检查并调用 CameraShakeNotify（参数顺序根据 CameraMode 的实现）
        if (CameraEffectDataBase[i].CameraModeInstance != nullptr && CameraEffectDataBase[i].Curve != nullptr)
        {
            // 重置时间戳（可选）
            CameraEffectDataBase[i].Stamp = 0.f;
            // 调用 CameraShakeNotify：传入 TimerHandle、Curve、EffectType、Stamp
            CameraEffectDataBase[i].CameraModeInstance->CameraShakeNotify(
                CameraEffectDataBase[i].TimerHandle,
                CameraEffectDataBase[i].EffectType,
                CameraEffectDataBase[i].Curve,
                CameraEffectDataBase[i].Stamp
            );
        }
    }
}

void UNeonSkillGameplayAbilityBase::ClearCameraHandlesByMapId(int32 MapId)
{
	if(HasAuthority(&CurrentActivationInfo) || !GetWorld()) return; 
	for (int32 i = 0; i < CameraEffectDataBase.Num(); ++i)
	{
		if (CameraEffectDataBase[i].SourceMapId == MapId)
		{
			// 清除计时器句柄
			GetWorld()->GetTimerManager().ClearTimer(CameraEffectDataBase[i].TimerHandle);
			CameraEffectDataBase[i].TimerHandle = FTimerHandle();
			// 可选：重置时间戳或其他状态
			CameraEffectDataBase[i].Stamp = 0.f;
			// 如果需要也可以释放/置空 CameraModeInstance 或 Curve（视具体需求）
			// CameraEffectDataBase[i].CameraModeInstance = nullptr;
			// CameraEffectDataBase[i].Curve = nullptr;
		}
	}
}
#pragma endregion
