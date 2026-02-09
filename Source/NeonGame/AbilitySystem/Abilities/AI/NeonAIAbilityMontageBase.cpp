#include "NeonAIAbilityMontageBase.h"

#include "BlueprintNodeHelpers.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAISettings.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAICharacterMovementComponent.h"
#include "AI/Component/NeonAIInteractionTargetComponent.h"
#include "AI/Data/NeonAIAnimConfigDataAsset.h"
#include "AI/Data/NeonAIPawnDataAsset.h"
#include "ClassGenerator/ASClass.h"
#include "AI/Component/NeonAIAbilitySystemComponent.h"
#include "Engine/BlueprintGeneratedClass.h"


UNeonAIAbilityMontageBase::UNeonAIAbilityMontageBase()
{
	bRandomChooseMontage = true;
	bChooseMontagePreActivation = true;
	AbilityMontageChooseSource = static_cast<uint8>(ENeonAIAbilityAnimMontageChooseSource::All);
	bServerMeshRefreshBones = true;

	const UClass* StopedClass = UNeonAIAbilityMontageBase::StaticClass();
	{
		static FName FuncName = TEXT("K2_ChooseMontageToPlay");
		bHasBlueprintChooseMontageToPlay = BlueprintNodeHelpers::HasBlueprintFunction(FuncName, *this, *StopedClass);
	}

	{
		static FName FuncName = FName(TEXT("K2_OnAnimMontageFinishedNormally"));
		bHasBlueprintOnAnimMontageFinishedNormally = BlueprintNodeHelpers::HasBlueprintFunction(FuncName, *this, *StopedClass);
	}

	{
		static FName FuncName = FName(TEXT("K2_OnAnimMontageFinishedAbnormally"));
		bHasBlueprintOnAnimMontageFinishedAbnormally = BlueprintNodeHelpers::HasBlueprintFunction(FuncName, *this, *StopedClass);
	}

	{
		static FName FuncName = FName(TEXT("K2_OnReceivedInjuredEvent"));
		bHasBlueprintOnReceivedInjuredEvent = BlueprintNodeHelpers::HasBlueprintFunction(FuncName, *this, *StopedClass);
	}

	{
		static FName FuncName = FName(TEXT("K2_OnReceivedAttackHitEvent"));
		bHasBlueprintOnReceivedAttackHitEvent = BlueprintNodeHelpers::HasBlueprintFunction(FuncName, *this, *StopedClass);
	}

	{
		static FName FuncName = FName(TEXT("K2_OnReceivedGameplayEvent"));
		bHasBlueprintOnReceivedGameplayEvent = BlueprintNodeHelpers::HasBlueprintFunction(FuncName, *this, *StopedClass);
	}

	{
		static FName FuncName = FName(TEXT("K2_OnAnimMontageFinishedBlendOut"));
		bHasBlueprintOnAnimMontageFinishedBlendOut = BlueprintNodeHelpers::HasBlueprintFunction(FuncName, *this, *StopedClass);
	}
}

void UNeonAIAbilityMontageBase::PostInitProperties()
{
	Super::PostInitProperties();
	FGameplayTagContainer EventTags = UE::NeonAI::CombineObservedEventTags(ObservedEventTypes);
	if (!ObservedEventTags.HasAllExact(EventTags))
	{
		ObservedEventTags.AppendTags(EventTags);
	}

	ENeonAIAbilityAnimMontageChooseSource ChooseSource = (ENeonAIAbilityAnimMontageChooseSource)AbilityMontageChooseSource;
	bShowAbilityMontageConfigs = EnumHasAllFlags(ChooseSource, ENeonAIAbilityAnimMontageChooseSource::AbilityConfig);
}

#if WITH_EDITOR
void UNeonAIAbilityMontageBase::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	if (PropertyChangedEvent.Property)
	{
		if (PropertyChangedEvent.Property->GetFName() == GET_MEMBER_NAME_CHECKED(UNeonAIAbilityMontageBase, GetAssetTags()))
		{
			ActivationOwnedTags.AppendTags(GetAssetTags());
		}
		else if (PropertyChangedEvent.Property->GetFName() == GET_MEMBER_NAME_CHECKED(UNeonAIAbilityMontageBase, ObservedEventTypes))
		{
			FGameplayTagContainer AllEventTags = UE::NeonAI::CombineObservedEventTags((int32)ENeonAIAbilityEventType::All);
			ObservedEventTags.RemoveTags(AllEventTags);
			FGameplayTagContainer EventTags = UE::NeonAI::CombineObservedEventTags(ObservedEventTypes);
			ObservedEventTags.AppendTags(EventTags);
		}
		else if (PropertyChangedEvent.Property->GetFName() == GET_MEMBER_NAME_CHECKED(UNeonAIAbilityMontageBase, AbilityMontageChooseSource))
		{
			ENeonAIAbilityAnimMontageChooseSource ChooseSource = (ENeonAIAbilityAnimMontageChooseSource)AbilityMontageChooseSource;
			bShowAbilityMontageConfigs = EnumHasAllFlags(ChooseSource, ENeonAIAbilityAnimMontageChooseSource::AbilityConfig);
		}
	}
}
#endif

bool UNeonAIAbilityMontageBase::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                   const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
                                                   const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	const AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	// 检查动画插槽是否可用
	if (bool bShouldCheckMontageSlot = BlockAbilityWhenActiveMontageSlots.Num() > 0)
	{
		if (!CheckActiveMontageSlotsPass(ActorInfo))
		{
			if (OptionalRelevantTags) OptionalRelevantTags->AddTag(NeonAIAbilityTags::Ability_ActivateFail_MontageSlotCheck);
			NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from CheckActiveMontageSlotsPass"), __FUNCTION__, *GetNameSafe(AvatarActor), *GetNameSafe(this));
			return false;
		}
	}

	if (bChooseMontagePreActivation)
	{
		int32 SearchStartMontageIndex = bRandomChooseMontage ? FMath::RandRange(0, GetMontageConfigsNum() - 1) : 0;
		const FNeonAIAbilityMontageChooseInputParams InputParams(ActorInfo, nullptr, SearchStartMontageIndex);
		FNeonAIAbilityMontageChooseOutputParams OutputParams;
		if (!ChooseMontageToPlay(InputParams, OutputParams))
		{
			if (OptionalRelevantTags) OptionalRelevantTags->AddTag(NeonAIAbilityTags::Ability_ActivateFail_MontageChoose);
			NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from ChooseMontageToPlay"), __FUNCTION__, *GetNameSafe(AvatarActor), *GetNameSafe(this));
			return false;
		}
	}

	return true;
}

void UNeonAIAbilityMontageBase::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (bServerMeshRefreshBones)
	{
		EnableServerCharacterMeshRefreshBones();
	}
	
	if (!bChooseMontagePreActivation)
	{
		int32 MontageSearchStartIndex = bRandomChooseMontage ? FMath::RandRange(0, GetMontageConfigsNum() - 1) : 0;
		FNeonAIAbilityMontageChooseInputParams InputParams(ActorInfo, TriggerEventData, MontageSearchStartIndex);
		FNeonAIAbilityMontageChooseOutputParams OutputParams;
		if (!ChooseMontageToPlay(InputParams, OutputParams))
		{
			NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from ChooseMontageToPlay"), __FUNCTION__, *GetNameSafe(GetNeonAICharacter()), *GetNameSafe(this));
			MarkActivateFailed();
			K2_EndAbility();
			return;
		}
	}
	
	if (const UAnimMontage* AnimMontage = LastChosenMontage.Get())
	{
		if (ActorInfo->AvatarActor.Get() && ActorInfo->AvatarActor->GetLocalRole() == ROLE_Authority)
		{
			K2_CommitAbilityCost(false);
		}
		if (bAutoPlayMontageWhenAbilityActivated)
		{
			if (!PlayAbilityMontage(AnimMontage))
			{
				NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, failed from PlayAbilityMontage(AnimMontage) %s"), __FUNCTION__, *GetNameSafe(GetNeonAICharacter()), *GetNameSafe(this), *GetNameSafe(AnimMontage));
				MarkActivateFailed();
				K2_EndAbility();
				return;
			}
		}
		
		TryFrozenControllerRotationUpdate();
	}
	/*
	* @FZJ:如果没montage也可以不结束
	else
	{
		NA_LOG(Log, TEXT("%hs, %s, %s, failed from LastChosenMontage"), __FUNCTION__, *GetNameSafe(GetNeonAICharacter()), *GetNameSafe(this));
		MarkActivateFailed();
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
	}*/
}

void UNeonAIAbilityMontageBase::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	if (bHasChangeAnimTickOption)
	{
		DisableServerCharacterMeshRefreshBones();
	}
	
	if (MontageTask)
	{
		MontageTask->UnbindAllDelegate();
		MontageTask = nullptr;
	}
	LastChosenMontage.Reset();
	LastChosenMontageSource = ENeonAIAbilityAnimMontageChooseSource::None;
	ResumeControllerRotationUpdate();

	// 重置攻击缓存位置
	if (bHasCachedAttackLocation)
	{
		if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
		{
			AICharacter->ResetCachedAttackLocation();
		}
		bHasCachedAttackLocation = false;
	}
}

bool UNeonAIAbilityMontageBase::PlayAbilityMontage(const UAnimMontage* AbilityMontage, float PlayRate,
                                                   const FName& StartSection, bool bStopWhenAbilityEnds, float RootMotionTranslationScale)
{
	return PlayAbilityMontageInternal(AbilityMontage, PlayRate, StartSection, bStopWhenAbilityEnds, RootMotionTranslationScale);
}

bool UNeonAIAbilityMontageBase::ChooseMontageToPlay(const FNeonAIAbilityMontageChooseInputParams& InputParams,
                                                    FNeonAIAbilityMontageChooseOutputParams& OutputParams) const
{
	const bool bSuccess = ChooseMontageToPlayInternal(InputParams, OutputParams);
	if (bSuccess)
	{
		LastChosenMontage = OutputParams.ChosenMontage;
		LastChosenMontageIndex = OutputParams.ChosenMontageIndex;
		LastChosenMontageSource = OutputParams.ChosenMontageSource;
	}
	else
	{
		LastChosenMontageIndex = INDEX_NONE;
		LastChosenMontage.Reset();
		LastChosenMontageSource = ENeonAIAbilityAnimMontageChooseSource::None;
	}
	return bSuccess;
}

bool UNeonAIAbilityMontageBase::ChooseMontageToPlayInternal(const FNeonAIAbilityMontageChooseInputParams& InputParams,
	FNeonAIAbilityMontageChooseOutputParams& OutputParams) const
{
	if (bHasBlueprintChooseMontageToPlay)
	{
		return K2_ChooseMontageToPlay(InputParams, OutputParams);
	}

	ENeonAIAbilityAnimMontageChooseSource ChooseSource = (ENeonAIAbilityAnimMontageChooseSource)AbilityMontageChooseSource;

	if (RuntimeOverrideInfo.IsSet() && !RuntimeOverrideInfo->MontageConfigs.IsEmpty() && EnumHasAllFlags(ChooseSource, ENeonAIAbilityAnimMontageChooseSource::RuntimeOverride))
	{
		int32 SearchStartIndex = InputParams.SearchStartMontageIndex;
		if (SearchStartIndex < 0 || SearchStartIndex >= RuntimeOverrideInfo->MontageConfigs.Num())
		{
			NEON_UE_LOG(this, LogNeonAI, Error, TEXT("%hs, %s, SearchStartMontageIndex %d is out of range [0, %d)"), __FUNCTION__, *GetNameSafe(this), SearchStartIndex, RuntimeOverrideInfo->MontageConfigs.Num());
			SearchStartIndex = 0;
		}
		
		int PassIndex = CheckNeonAIConditionPassIndex(RuntimeOverrideInfo->MontageConfigs, SearchStartIndex, &InputParams.ActorInfo, &InputParams.TriggerEventData);
		if (PassIndex >= 0 && PassIndex < RuntimeOverrideInfo->MontageConfigs.Num())
		{
			if (UAnimMontage* AnimMontage = RuntimeOverrideInfo->MontageConfigs[PassIndex].Montage.LoadSynchronous())
			{
				OutputParams.ChosenMontageIndex = PassIndex;
				OutputParams.ChosenMontage = AnimMontage;
				OutputParams.ChosenMontageSource = ENeonAIAbilityAnimMontageChooseSource::RuntimeOverride;
				return true;
			}
		}
	}
	
	if (InputParams.TriggerEventData.EventTag.IsValid() && EnumHasAllFlags(ChooseSource, ENeonAIAbilityAnimMontageChooseSource::TriggerData))
	{
		if (const UAnimMontage* AnimMontage = Cast<UAnimMontage>(InputParams.TriggerEventData.OptionalObject))
		{
			OutputParams.ChosenMontageIndex = INDEX_NONE;
			OutputParams.ChosenMontage = AnimMontage;
			OutputParams.ChosenMontageSource = ENeonAIAbilityAnimMontageChooseSource::TriggerData;
			return true;
		}
	}

	if (InputParams.ActorInfo.OwnerActor.IsValid() && EnumHasAllFlags(ChooseSource, ENeonAIAbilityAnimMontageChooseSource::ChooserTable))
	{
		if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(InputParams.ActorInfo.AvatarActor))
		{
			const UNeonAIPawnData* PawnData = AICharacter->GetAIPawnData();
			if (ensure(PawnData) && PawnData->AnimChooserTable)
			{
				FNeonAIAnimMontagePlaybackParams PlaybackParams;
				FNeonAIAnimMontageChooserFilterParams FilterParams = AICharacter->MakeAnimMontageChooserFilterParams();
				FilterParams.AnimMontageChooserType = ENeonAIAnimMontageChooserType::Ability;
				FilterParams.FilterTags = GetAssetTags();
				OutputParams.ChosenMontage = UNeonAIBlueprintLibrary::EvaluateAnimMontageChooser(PawnData->AnimChooserTable, FilterParams, PlaybackParams);
				OutputParams.ChosenMontageIndex = INDEX_NONE;
				OutputParams.ChosenMontageSource = ENeonAIAbilityAnimMontageChooseSource::ChooserTable;
				if (IsValid(OutputParams.ChosenMontage))
				{
					return true;
				}
			}
		}
	}
	
	if (!AbilityMontages.IsEmpty() && EnumHasAllFlags(ChooseSource, ENeonAIAbilityAnimMontageChooseSource::AbilityConfig))
	{
		int32 SearchStartIndex = InputParams.SearchStartMontageIndex;
		if (SearchStartIndex < 0 || SearchStartIndex >= AbilityMontages.Num())
		{
			NEON_UE_LOG(this, LogNeonAI, Error, TEXT("%hs, %s, SearchStartMontageIndex %d is out of range [0, %d)"), __FUNCTION__, *GetNameSafe(this), SearchStartIndex, AbilityMontages.Num());
			SearchStartIndex = 0;
		}
		
		int PassIndex = CheckNeonAIConditionPassIndex(AbilityMontages, SearchStartIndex, &InputParams.ActorInfo, &InputParams.TriggerEventData);
		if (PassIndex >= 0 && PassIndex < AbilityMontages.Num())
		{
			if (UAnimMontage* AnimMontage = AbilityMontages[PassIndex].Montage.LoadSynchronous())
			{
				OutputParams.ChosenMontageIndex = PassIndex;
				OutputParams.ChosenMontage = AnimMontage;
				OutputParams.ChosenMontageSource = ENeonAIAbilityAnimMontageChooseSource::AbilityConfig;
				return true;
			}
		}
	}
	
	return false;
}

bool UNeonAIAbilityMontageBase::PlayAbilityMontageInternal(const UAnimMontage* AbilityMontage, float PlayRate,
	const FName& StartSection, bool bStopWhenAbilityEnds, float RootMotionTranslationScale)
{
	if (IsValid(AbilityMontage))
	{
		FName TaskName = FName(*FString::Printf(TEXT("%s_%s_%s"), *GetNameSafe(GetNeonAICharacter()), *GetName(), *AbilityMontage->GetName()));

		UAnimMontage* MutableAbilityMontage = const_cast<UAnimMontage*>(AbilityMontage);
		MontageTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(this, TaskName, MutableAbilityMontage,
			ObservedEventTags, PlayRate, StartSection, bStopWhenAbilityEnds, RootMotionTranslationScale);

		if (IsValid(MontageTask))
		{
			MontageTask->OnCompleted.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskCompleted);
			MontageTask->OnBlendOut.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskBlendOut);
			// Task 触发失败或者 Ability主动Cancel都会触发
			MontageTask->OnCancelled.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskCancelled);
			MontageTask->OnInterrupted.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskInterrupted);
			MontageTask->EventReceived.AddUniqueDynamic(this, &ThisClass::OnAnimMontageTaskReceivedEvent);
			MontageTask->ReadyForActivation();
			return true;
		}
	}
	NEON_UE_LOG(this, LogNeonAI, Error, TEXT("%hs, %s, %s, failed %s"), __FUNCTION__, *GetNameSafe(GetNeonAICharacter()), *GetNameSafe(this), *GetNameSafe(AbilityMontage));
	return false;
}

bool UNeonAIAbilityMontageBase::CheckActiveMontageSlotsPass(const FGameplayAbilityActorInfo* ActorInfo) const
{
	if (ActorInfo == nullptr || ActorInfo->AvatarActor.Get() == nullptr)
	{
		return false;
	}
	const ANeonAICharacter* NeonAI = Cast<ANeonAICharacter>(ActorInfo->AvatarActor.Get());
	if (USkeletalMeshComponent* SkeletalMeshComponent = NeonAI->GetMesh())
	{
		if (UAnimInstance* AnimInstance = SkeletalMeshComponent->GetAnimInstance())
		{
			for (FName SlotName : BlockAbilityWhenActiveMontageSlots)
			{
				if (AnimInstance->IsSlotActive(SlotName))
				{
					return false;
				}

				// if (AnimInstance->GetSlotMontageLocalWeight(SlotName) > 0.f)
				// {
				// 	return false;
				// }
			}
		}
	}
	return true;
}

int UNeonAIAbilityMontageBase::CheckNeonAIConditionPassIndex(const TArray<FNeonAIAbilityAnimMontageConfig>& MontageConfigs,
                                                             int32 SearchStartIndex, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* TriggerEventData) const
{
	const ANeonAICharacter* NeonAI = ActorInfo ? Cast<ANeonAICharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	if (NeonAI == nullptr || MontageConfigs.IsEmpty())
	{
		return -1;
	}
	const UNeonAIConditionSchema* DefaultSchemaObj = GetDefault<UNeonAIConditionSchema>();
	FNeonAIConditionInjuredData InjuredData;
	FNeonAIConditionTargetData TargetData;
	FNeonAIConditionAITransformData TransformData;
	
	FWorldConditionContextData ContextData(*DefaultSchemaObj);
	InjuredData.InjuredFlags = NeonAI->GetInjuredFlags();
	ContextData.SetContextData(DefaultSchemaObj->GetInjuredDataRef(), &InjuredData);

	if (TriggerEventData)
	{
		TargetData.TargetActor = IsValid(TriggerEventData->Target) ? TriggerEventData->Target : TriggerEventData->Instigator;
		if (TargetData.TargetActor.IsValid())
		{
			TargetData.TargetLocation = TargetData.TargetActor.Get()->GetActorLocation();
			TargetData.TargetRotation = TargetData.TargetActor.Get()->GetActorRotation();
		}
		else if (TriggerEventData->TargetData.Num() > 0)
		{
			if (const FGameplayAbilityTargetData* TriggerTargetData = TriggerEventData->TargetData.Get(0))
			{
				if (TriggerTargetData->HasOrigin())
				{
					TargetData.TargetLocation = TriggerTargetData->GetOrigin().GetLocation();
					TargetData.TargetRotation = TriggerTargetData->GetOrigin().GetRotation().Rotator();
				}
				else if (TriggerTargetData->HasEndPoint())
				{
					TargetData.TargetLocation = TriggerTargetData->GetEndPoint();
					TargetData.TargetRotation = TriggerTargetData->GetEndPointTransform().Rotator();
				}
			}
		}
	}
	else if (const AActor* TargetActor = GetTargetActor())
	{
		TargetData.TargetActor = TargetActor;
		if (IsValid(TargetActor))
		{
			TargetData.TargetLocation = TargetActor->GetActorLocation();
			TargetData.TargetRotation = TargetActor->GetActorRotation();
		}
	}
	ContextData.SetContextData(DefaultSchemaObj->GetTargetDataRef(), &TargetData);

	TransformData.AILocation = NeonAI->GetActorLocation();
	TransformData.AIRotation = NeonAI->GetActorRotation();
	ContextData.SetContextData(DefaultSchemaObj->GetAITransformDataRef(), &TransformData);

	
	for (int i = 0; i < MontageConfigs.Num(); ++i)
	{
		int RealMontageIndex = (i + SearchStartIndex) % MontageConfigs.Num();
		const FNeonAIAbilityAnimMontageConfig& AbilityMontageConfig = MontageConfigs[RealMontageIndex];
		if (!AbilityMontageConfig.Montage.IsNull())
		{
			FWorldConditionQueryState QueryState;
			QueryState.Initialize(*NeonAI, AbilityMontageConfig.Condition.Condition);
			const FWorldConditionContext Context(QueryState, ContextData);
			if (Context.Activate())
			{
				auto Result = Context.IsTrue();
				Context.Deactivate();
				if (Result)
				{
					return RealMontageIndex;
				}
			}
		}
	}
	return -1;
}

#pragma region Montage Delegates

int UNeonAIAbilityMontageBase::GetMontageConfigsNum() const
{
	ENeonAIAbilityAnimMontageChooseSource ChooseSource = (ENeonAIAbilityAnimMontageChooseSource)AbilityMontageChooseSource;
	if (RuntimeOverrideInfo.IsSet() && RuntimeOverrideInfo->IsValidOverrideMontageConfigs() &&
	 	EnumHasAllFlags(ChooseSource, ENeonAIAbilityAnimMontageChooseSource::RuntimeOverride))
	{
		return RuntimeOverrideInfo->MontageConfigs.Num();
	}
	else if (EnumHasAllFlags(ChooseSource, ENeonAIAbilityAnimMontageChooseSource::AbilityConfig))
	{
		return AbilityMontages.Num();
	}
	return 0;
}

void UNeonAIAbilityMontageBase::OnAnimMontageTaskCompleted(FGameplayTag EventTag, FGameplayEventData EventData)
{
	OnAnimMontageFinishedNormally();
}

void UNeonAIAbilityMontageBase::OnAnimMontageTaskBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	OnAnimMontageFinishedBlendOut();
}

void UNeonAIAbilityMontageBase::OnAnimMontageTaskInterrupted(FGameplayTag EventTag, FGameplayEventData EventData)
{
	OnAnimMontageFinishedAbnormally();
}

void UNeonAIAbilityMontageBase::OnAnimMontageTaskCancelled(FGameplayTag EventTag, FGameplayEventData EventData)
{
	// TODO: 使用传入的Tag来区分不同的取消原因
	if (EventData.EventMagnitude >= 0.f) // 暂时使用EventMagnitude来代表取消原因 < 0 代表动画激活失败
	{
		OnAnimMontageFinishedAbnormally();
	}
}

void UNeonAIAbilityMontageBase::OnAnimMontageTaskReceivedEvent(FGameplayTag EventTag, FGameplayEventData EventData)
{
	const UNeonAIAbilitySettings* AbilitySettings = UNeonAIAbilitySettings::Get();
	if (!AbilitySettings)
	{
		return;
	}

	ENeonAIAbilityEventType ObservedTypes = static_cast<ENeonAIAbilityEventType>(ObservedEventTypes);
	
	if (EnumHasAnyFlags(ObservedTypes, ENeonAIAbilityEventType::AttackHit))
	{
		if (AbilitySettings->AttackHitEventTags.HasTag(EventTag))
		{
			OnReceivedAttackHitEvent(EventTag, EventData);
		}
	}
	if (EnumHasAnyFlags(ObservedTypes, ENeonAIAbilityEventType::Injured))
	{
		for (const FGameplayTag& InjuredTag : AbilitySettings->InjuredEventTags)
		{
			if (EventTag.MatchesTag(InjuredTag))
			{
				OnReceivedInjuredEvent(EventTag, EventData);
				break;
			}
		}
	}
	if (EnumHasAnyFlags(ObservedTypes, ENeonAIAbilityEventType::AttackStart))
	{
		if (AbilitySettings->AttackStartEventTags.HasTag(EventTag))
		{
			OnReceivedAttackStartEvent(EventTag, EventData);
		}
	}
	
	if (bHasBlueprintOnReceivedGameplayEvent)
	{
		K2_OnReceivedGameplayEvent(EventTag, EventData);
	}
}

void UNeonAIAbilityMontageBase::OnAnimMontageFinishedNormally()
{
	if (bHasBlueprintOnAnimMontageFinishedNormally)
	{
		K2_OnAnimMontageFinishedNormally();
	}
	if (bEndAbilityOnMontageFinishedNormally)
	{
		K2_EndAbility();
	}
	
}

void UNeonAIAbilityMontageBase::OnAnimMontageFinishedAbnormally()
{
	if (bHasBlueprintOnAnimMontageFinishedAbnormally)
	{
		K2_OnAnimMontageFinishedAbnormally();
	}
	if (bEndAbilityOnMontageFinishedAbnormally)
	{
		K2_EndAbility();
	}
}

void UNeonAIAbilityMontageBase::OnAnimMontageFinishedBlendOut()
{
	if (bHasBlueprintOnAnimMontageFinishedBlendOut)
	{
		K2_OnAnimMontageFinishedBlendOut();
	}
	if (bEndAbilityOnMontageFinishedBlendOut)
	{
		K2_EndAbility();
	}
}

void UNeonAIAbilityMontageBase::OnReceivedInjuredEvent(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (bHasBlueprintOnReceivedInjuredEvent)
	{
		K2_OnReceivedInjuredEvent(EventTag, EventData);
	}

	FNeonAIConditionQueryDefinition ConditionQuery;
	// 从AbilityConfig中选择的蒙太奇，需要检查条件是否满足
	if (LastChosenMontageSource == ENeonAIAbilityAnimMontageChooseSource::AbilityConfig &&
		LastChosenMontageIndex >= 0 && LastChosenMontageIndex < AbilityMontages.Num())
	{
		ConditionQuery = AbilityMontages[LastChosenMontageIndex].Condition;
	}
	else if (LastChosenMontageSource == ENeonAIAbilityAnimMontageChooseSource::RuntimeOverride && RuntimeOverrideInfo.IsSet() &&
		LastChosenMontageIndex >= 0 && LastChosenMontageIndex < RuntimeOverrideInfo->MontageConfigs.Num())
	{
		ConditionQuery = RuntimeOverrideInfo->MontageConfigs[LastChosenMontageIndex].Condition;
	}

	if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
	{
		if (!UNeonAIBlueprintLibrary::CheckNeonAICondition(AICharacter, GetTargetActor(), ConditionQuery, true))
		{
			NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%s, %s, OnReceivedInjuredEvent condition check failed"), *GetNameSafe(AICharacter), *GetName());
			K2_EndAbility();
		}
	}
}

void UNeonAIAbilityMontageBase::OnReceivedAttackHitEvent(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (bHasBlueprintOnReceivedAttackHitEvent)
	{
		K2_OnReceivedAttackHitEvent(EventTag, EventData);
	}
}

void UNeonAIAbilityMontageBase::OnReceivedAttackStartEvent(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (const AActor* TargetActor = GetTargetActor())
	{
		// 设置攻击缓存位置
		if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
		{
			AICharacter->SetCachedAttackLocation(TargetActor->GetActorLocation());
		}
	}
}

#pragma endregion

void UNeonAIAbilityMontageBase::TryFrozenControllerRotationUpdate()
{
	ANeonAICharacter* AICharacter = GetNeonAICharacter();
	if (!AICharacter)
	{
		return;
	}
	CachedControllerRotation = FAISystem::InvalidRotation;
	if (bDisableVMMTurnInPlace)
	{
		if (ANeonAIController* AIController = Cast<ANeonAIController>(AICharacter->GetController()))
		{
			AIController->SetEnableRotationUpdate(false);
			CachedControllerRotation = AIController->GetControlRotation();
			AIController->SetControlRotation(AICharacter->GetActorRotation());
		}
	}
}

void UNeonAIAbilityMontageBase::ResumeControllerRotationUpdate()
{
	ANeonAICharacter* AICharacter = GetNeonAICharacter();
	if (!AICharacter)
	{
		return;
	}
	if (bDisableVMMTurnInPlace && FAISystem::IsValidRotation(CachedControllerRotation))
	{
		if (ANeonAIController* AIController = Cast<ANeonAIController>(AICharacter->GetController()))
		{
			AIController->SetEnableRotationUpdate(true);
			AIController->SetControlRotation(CachedControllerRotation);
			CachedControllerRotation = FAISystem::InvalidRotation;
		}
	}
}

void UNeonAIAbilityMontageBase::EnableServerCharacterMeshRefreshBones()
{
	if (!GetWorld() || GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		return;
	}
	// 开启DS 蒙太奇动画骨骼更新
	const FGameplayAbilityActorInfo& ActorInfo = GetActorInfo();
	if (ACharacter* Character = Cast<ACharacter>(ActorInfo.AvatarActor))
	{
		if (auto Mesh = Character->GetMesh())
		{
			bHasChangeAnimTickOption = true;
			CachedVisibilityBasedAnimTickOption = Mesh->VisibilityBasedAnimTickOption;
			Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		}
	}
}

void UNeonAIAbilityMontageBase::DisableServerCharacterMeshRefreshBones()
{
	if (!GetWorld() || GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		return;
	}

	bHasChangeAnimTickOption = false;
	// 关闭DS 蒙太奇动画骨骼更新
	const FGameplayAbilityActorInfo& ActorInfo = GetActorInfo();
	if (ACharacter* Character = Cast<ACharacter>(ActorInfo.AvatarActor))
	{
		if (auto Mesh = Character->GetMesh())
		{
			Mesh->VisibilityBasedAnimTickOption = CachedVisibilityBasedAnimTickOption;
		}
	}
}
