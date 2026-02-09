#include "NeonAIAbilityMeleeBase.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/NeonAILog.h"
#include "AI/NeonAISettings.h"
#include "Base/Components/NeonMeleeTraceComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Tools/NeonLogSetting.h"

UNeonAIAbilityMeleeBase::UNeonAIAbilityMeleeBase()
	: UNeonAIAbilityMontageBase()
{
	bCheckTargetActor = false;
	bEnableCombo = false;
	bRandomChooseMontage = true;
	ObservedEventTypes = static_cast<int32>(ENeonAIAbilityEventType::All);
	ComboTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Event.Montage.Shared.EnableCombo"), true));
	bServerMeshRefreshBones = true;
}

void UNeonAIAbilityMeleeBase::PostLoad()
{
	Super::PostLoad();
	if (bEnableCombo)
	{
		ObservedEventTags.AppendTags(ComboTags);
	}
}

bool UNeonAIAbilityMeleeBase::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                 const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
                                                 const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UNeonAIAbilityMeleeBase::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	const AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	// 可能会提前结束技能
	if (IsActive())
	{
		if (UNeonMeleeTraceComponent* MeleeTraceComponent = Cast<UNeonMeleeTraceComponent>(GetNeonAICharacter()->GetComponentByClass(UNeonMeleeTraceComponent::StaticClass())))
		{
			MeleeTraceComponent->OnMeleeTraceStart.AddUniqueDynamic(this, &UNeonAIAbilityMeleeBase::OnMeleeTraceStart);
		}
		RemainMeleeTimes = bEnableCombo ? ComboCount - 1 : 0;
		
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAI, Log, TEXT("%hs, %s, %s, ActivateAbility failed not active"), __FUNCTION__, *GetNameSafe(AvatarActor), *GetNameSafe(this));
	}
}

void UNeonAIAbilityMeleeBase::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	RemainMeleeTimes = -1;
	AppliedDamageActors.Empty();
	if (UNeonMeleeTraceComponent* MeleeTraceComponent = Cast<UNeonMeleeTraceComponent>(GetNeonAICharacter()->GetComponentByClass(UNeonMeleeTraceComponent::StaticClass())))
	{
		MeleeTraceComponent->OnMeleeTraceStart.RemoveDynamic(this, &UNeonAIAbilityMeleeBase::OnMeleeTraceStart);
	}
}

bool UNeonAIAbilityMeleeBase::TargetCheckPass(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer*
                                              SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::TargetCheckPass(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	return IsTargetInMeleeRange();
}

bool UNeonAIAbilityMeleeBase::IsTargetInMeleeRange() const
{
	return true;

#if 0
	// 跳过目标检测
	if (!bCheckTargetActor) return true;
	if (ANeonAICharacter* AICharacter = GetNeonAICharacter())
	{
		if (const AActor* TargetActor = GetTargetActor())
		{
			// const FVector TargetLocation = TargetActor->GetActorLocation();
			// const FVector MyLocation = AICharacter->GetActorLocation();
			// float CapsuleOffset = UE::NeonAI::GetZOffsetBetweenTwoActor(TargetActor, AICharacter);
			//
			// if (FVector::DistSquared2D(TargetLocation, MyLocation) > FMath::Square(AttackRange_DistanceXY))
			// {
			// 	NA_LOG(Log, TEXT("%hs, %s, %s, failed from IsTargetInMeleeRange, distance XY > %f"), __FUNCTION__, *GetNameSafe(GetNeonAICharacter()), *GetNameSafe(this), AttackRange_DistanceXY);
			// 	return false;
			// }
			//
			// if (FMath::Abs(TargetLocation.Z - MyLocation.Z) > AttackRange_DistanceZ + CapsuleOffset)
			// {
			// 	NA_LOG(Log, TEXT("%hs, %s, %s, failed from IsTargetInMeleeRange, distance Z > %f"), __FUNCTION__, *GetNameSafe(GetNeonAICharacter()), *GetNameSafe(this), AttackRange_DistanceZ + CapsuleOffset);
			// 	return false;
			// }
			//
			// const FVector ToTargetDirection2D = (TargetLocation - MyLocation).GetSafeNormal2D();
			// const FVector ForwardDirection2D = AICharacter->GetActorForwardVector().GetSafeNormal2D();
			//
			// float DotProduct = FVector::DotProduct(ForwardDirection2D, ToTargetDirection2D);
			// float Angle = FMath::RadiansToDegrees(FMath::Acos(DotProduct));
			//
			// if (Angle > AttackRange_Angle)
			// {
			// 	NA_LOG(Log, TEXT("%hs, %s, %s, failed from IsTargetInMeleeRange, angle > %f"), __FUNCTION__, *GetNameSafe(GetNeonAICharacter()), *GetNameSafe(this), AttackRange_Angle);
			// 	return false;
			// }
		}
	}
	return true;
#endif
}

bool UNeonAIAbilityMeleeBase::PlayAbilityMontage(const UAnimMontage* AbilityMontage, float PlayRate,
                                                 const FName& StartSection, bool bStopWhenAbilityEnds, float RootMotionTranslationScale)
{
	if (Super::PlayAbilityMontage(AbilityMontage, PlayRate, StartSection, bStopWhenAbilityEnds, RootMotionTranslationScale))
	{
		RemainMeleeTimes--;
		return true;
	}
	return false;
}

void UNeonAIAbilityMeleeBase::OnAnimMontageFinishedNormally()
{
	if (bEnableCombo && RemainMeleeTimes > 0)
	{
		if (bHasBlueprintOnAnimMontageFinishedNormally)
		{
			K2_OnAnimMontageFinishedNormally();
		}
		
		FNeonAIAbilityMontageChooseInputParams InputParams(CurrentActorInfo, GetEventData(), (LastChosenMontageIndex + 1) % GetMontageConfigsNum());
		FNeonAIAbilityMontageChooseOutputParams OutputParams;
		
		if (ChooseMontageToPlay(InputParams, OutputParams))
		{
			if (!PlayAbilityMontage(OutputParams.ChosenMontage))
			{
				K2_EndAbility();
			}
		}
		else
		{
			K2_EndAbility();
		}
	}
	else
	{
		Super::OnAnimMontageFinishedNormally();
	}
}

void UNeonAIAbilityMeleeBase::OnReceivedAttackHitEvent(FGameplayTag EventTag, FGameplayEventData EventData)
{
	Super::OnReceivedAttackHitEvent(EventTag, EventData);
	if (bEnableCommonDamageInfo)
	{
		FHitResult HitResult = UAbilitySystemBlueprintLibrary::GetHitResultFromTargetData(EventData.TargetData, 0);
		FGameplayEffectContextHandle MeleeEffectContextHandle = GetLyraAbilitySystemComponentFromActorInfo()->MakeEffectContext();
		UAbilitySystemBlueprintLibrary::EffectContextAddHitResult(MeleeEffectContextHandle, HitResult, true);
		AActor* TargetActor = const_cast<AActor*>(EventData.Target.Get());
		FNeonUnifiedDamageConfig Temp = GetDamageConfig();
		if (Temp.DamageTypeTag.IsValid() && TargetActor != nullptr && !AppliedDamageActors.Contains(TargetActor))
		{
			Temp.CommonDamageInfo.bUseCustomHitDirection = bUseCustomHitDir;
			Temp.CommonDamageInfo.CustomHitDirection = CustomHitDir;
			FNeonDamageResult DamageResult = ApplyPointDamageToTarget(TargetActor, Temp, HitResult);
			AppliedDamageActors.Add(TargetActor);
		}
		else
		{
			// GetLyraAbilitySystemComponentFromActorInfo()->ApplyGameplayEffectToTarget(MeleeGameplayEffect.GetDefaultObject(),
			// 	UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor), 0, MeleeEffectContextHandle);
		}
	}
}

void UNeonAIAbilityMeleeBase::OnMeleeTraceStart(FNeonMeleeTraceInstanceHandle TraceHandle, bool InUseCustomHitDir,
	float InCustomHitDir)
{
	bUseCustomHitDir = InUseCustomHitDir;
	CustomHitDir = InCustomHitDir;
}
