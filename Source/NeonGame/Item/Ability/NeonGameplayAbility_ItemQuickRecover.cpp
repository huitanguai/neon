// Copyright Epic Games, Inc. All Rights Reserved.


#include "NeonGameplayAbility_ItemQuickRecover.h"
#include "Engine/CurveTable.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Abilities/Tasks/NeonAbilityTask_PlayMontageWaitForEvent.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameplayEffectExecutionCalculation.h"
#include "Item/NeonBackpackComponent.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_ItemQuickRecover)



bool UNeonGameplayAbility_ItemQuickRecover::OnTick(float DeltaTime)
{

	return Super::OnTick(DeltaTime);
}

void UNeonGameplayAbility_ItemQuickRecover::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (bIsPlayeAnim)
	{
		this->K2_CancelAbility();
		return;
	}

	PlayAnim();


	DelayEnd();

}

void UNeonGameplayAbility_ItemQuickRecover::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	bIsPlayeAnim = false;

}

void UNeonGameplayAbility_ItemQuickRecover::OnMaxHoldTimeReached()
{
	K2_EndAbility();
	GetWorld()->GetTimerManager().ClearTimer(MaxHoldTimerHandle);
}

void UNeonGameplayAbility_ItemQuickRecover::OnMontageEnded(FGameplayTag EventTag, FGameplayEventData EventData)
{
	NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UNeonGameplayAbility_ItemQuickRecover::OnMontageEnded EventTag :%s "), *EventTag.ToString());
	if (EventTag == HealRecoverMontageEventTag)
	{
		K2_EndAbility();
	}

}

void UNeonGameplayAbility_ItemQuickRecover::OnMontageEventReceived(FGameplayTag EventTag, FGameplayEventData EventData)
{
	NEON_UE_LOG(this, LogNeonItem, Warning, TEXT("UNeonGameplayAbility_ItemQuickRecover::OnMontageEventReceived EventTag :%s "), *EventTag.ToString());
	if (EventTag == HealRecoverMontageEventTag)
	{
		DoAddGameplayEffect();
		bIsPlayeAnim = false;
	}
}

void UNeonGameplayAbility_ItemQuickRecover::DoAddGameplayEffect()
{
	ALyraCharacter* LyraCharacter = GetLyraCharacterFromActorInfo();
	if (!IsValid(LyraCharacter))
	{
		return;
	}
	UNeonBackpackComponent* BackpackComponent = LyraCharacter->GetBackpackComponent();
	if (!IsValid(BackpackComponent))
	{
		return;
	}
	int32 CureItemID = BackpackComponent->GetWheelSelectCureItemID();
	if (HealRecoverEffectMap.Contains(CureItemID))
	{
		GE_Heal_Recovery_Handler = BP_ApplyGameplayEffectToOwner(HealRecoverEffectMap[CureItemID], GetAbilityLevel());
	}
	if (EnergyRecoverEffectMap.Contains(CureItemID))
	{
		GE_Energy_Recovery_Handler = BP_ApplyGameplayEffectToOwner(EnergyRecoverEffectMap[CureItemID], GetAbilityLevel());
	}
	if (SpecificDrugEffectMap.Contains(CureItemID))
	{
		GE_Energy_Recovery_Handler = BP_ApplyGameplayEffectToOwner(SpecificDrugEffectMap[CureItemID], GetAbilityLevel());
	}
	
	
	if (HasAuthority(&CurrentActivationInfo))
	{
		this->K2_CommitAbilityCost();
		DoSimulationHpHud();
		DoSimulationEpHud();
	}
}

void UNeonGameplayAbility_ItemQuickRecover::PlayAnim()
{
	if (!HealRecoverMontage)
	{
		DoAddGameplayEffect();
		return;
	}
	//GetWorld()->GetTimerManager().SetTimer(MaxHoldTimerHandle, this, &UNeonGameplayAbility_ItemQuickRecover::OnMaxHoldTimeReached, MaxHoldTime, false);
	
	bIsPlayeAnim = true;
	UNeonAbilityTask_PlayMontageWaitForEvent* MontageTask = UNeonAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
		this, NAME_None, HealRecoverMontage, FGameplayTagContainer());
	if (MontageTask)
	{
		MontageTask->OnBlendOut.AddDynamic(this, &UNeonGameplayAbility_ItemQuickRecover::OnMontageEnded);
		MontageTask->OnCompleted.AddDynamic(this, &UNeonGameplayAbility_ItemQuickRecover::OnMontageEnded);
		MontageTask->OnInterrupted.AddDynamic(this, &UNeonGameplayAbility_ItemQuickRecover::OnMontageEnded);
		MontageTask->OnCancelled.AddDynamic(this, &UNeonGameplayAbility_ItemQuickRecover::OnMontageEnded);
		MontageTask->EventReceived.AddDynamic(this, &UNeonGameplayAbility_ItemQuickRecover::OnMontageEventReceived);
		MontageTask->ReadyForActivation();
	}

	if (!HealRecoverMontageEventTag.IsValid())
	{
		DoAddGameplayEffect();
	}
	//UAbilityTask_PlayMontageAndWait* PlayMontageAndWaitTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, HealRecoverMontage);
	//PlayMontageAndWaitTask->OnCompleted.AddUniqueDynamic(this, &UNeonGameplayAbility_ItemQuickRecover::K2_EndAbility);
	//PlayMontageAndWaitTask->OnCancelled.AddUniqueDynamic(this, &UNeonGameplayAbility_ItemQuickRecover::K2_EndAbility);
	//PlayMontageAndWaitTask->OnInterrupted.AddUniqueDynamic(this, &UNeonGameplayAbility_ItemQuickRecover::K2_EndAbility);
	//PlayMontageAndWaitTask->ReadyForActivation();
}

void UNeonGameplayAbility_ItemQuickRecover::DelayEnd()
{
	if (!GetWorld()) return;

	FTimerHandle Heal_Recover_TimerHandle;
	GetWorld()->GetTimerManager().SetTimer(Heal_Recover_TimerHandle, this, &UNeonGameplayAbility_ItemQuickRecover::K2_EndAbility, MaxHoldTime);
}

void UNeonGameplayAbility_ItemQuickRecover::DoSimulationHpHud()
{
	ALyraCharacter* LChara = GetLyraCharacterFromActorInfo();
	if (!IsValid(LChara)) return;
	ULyraAbilitySystemComponent* LASC = LChara->GetLyraAbilitySystemComponent();
	if (!IsValid(LASC)) return;
	const FActiveGameplayEffect* ActiveEffect = LASC->GetActiveGameplayEffect(GE_Heal_Recovery_Handler);
	if (!ActiveEffect) return;
	bool ExecutePeriodic = ActiveEffect->Spec.Def->bExecutePeriodicEffectOnApplication;
	float Duration = ActiveEffect->GetDuration();
	float Period = ActiveEffect->GetPeriod();
	//float ModifiersValue = LASC->GetGameplayEffectMagnitude(GE_Heal_Recovery_Handler, ULyraHealthSet::GetHealingAttribute());
	float ModifiersValue = GetAttributeGEModifiersValue(ULyraHealthSet::GetHealingAttribute(), LASC, ActiveEffect);
	float ExecutionsValue = GetGEExecutionsValue(LASC, ActiveEffect);
	float PeriodValue = ModifiersValue + ExecutionsValue;
	float TagetValue = (int32(ExecutePeriodic) + Duration / Period) * PeriodValue;
	float t = Duration - FMath::Fmod(Duration, Period);
	float Speed = t > 0 ? (TagetValue / t) : TagetValue;
	ULyraHealthComponent* LHComp = LChara->GetHealthComponent();
	if (!IsValid(LHComp)) return;
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (!IsValid(GlobalSettings)) return;
	LHComp->NotifyPlayRecoveryHud(GlobalSettings->MessageTag_Hud_PlayHP, FCString::Atoi(*GE_Heal_Recovery_Handler.ToString()), TagetValue, Speed);
}

float UNeonGameplayAbility_ItemQuickRecover::GetAttributeGEModifiersValue(const FGameplayAttribute &Attribute, ULyraAbilitySystemComponent* LASC, const FActiveGameplayEffect* ActiveEffect)
{
	float ModifiersValue{ 0.f };
	if (!IsValid(LASC) || !ActiveEffect) return ModifiersValue;

	const FGameplayEffectSpec& EffectSpec = ActiveEffect->Spec;

	for (int32 ModIdx = 0; ModIdx < EffectSpec.Modifiers.Num(); ++ModIdx)
	{
		if (!IsValid(EffectSpec.Def))
		{
			continue;
		}
		const FGameplayModifierInfo& ModDef = EffectSpec.Def->Modifiers[ModIdx];

		const FModifierSpec& ModSpec = EffectSpec.Modifiers[ModIdx];
		if (!ModDef.SourceTags.IsEmpty() && !ModDef.SourceTags.RequirementsMet(EffectSpec.CapturedSourceTags.GetActorTags()))
		{
			continue;
		}

		if (!ModDef.TargetTags.IsEmpty() && !ModDef.TargetTags.RequirementsMet(EffectSpec.CapturedTargetTags.GetActorTags()))
		{
			continue;
		}
		if (ModDef.Attribute == Attribute)
		{
			ModifiersValue += ModSpec.GetEvaluatedMagnitude();
		}
	}
	return ModifiersValue;
}

float UNeonGameplayAbility_ItemQuickRecover::GetGEExecutionsValue(ULyraAbilitySystemComponent* LASC, const FActiveGameplayEffect* ActiveEffect)
{
	float ExecutionsValue{ 0.f };
	if (!IsValid(LASC) || !ActiveEffect) return ExecutionsValue;
	const FGameplayEffectSpec& EffectSpec = ActiveEffect->Spec;
	FGameplayEffectSpec EffectSpecRead = EffectSpec;
	
	for (const FGameplayEffectExecutionDefinition& CurExecDef : EffectSpec.Def->Executions)
	{
		bool bRunConditionalEffects = true;
		if (!IsValid(CurExecDef.CalculationClass)) continue;
		const UGameplayEffectExecutionCalculation* ExecCDO = CurExecDef.CalculationClass->GetDefaultObject<UGameplayEffectExecutionCalculation>();
		if (!IsValid(ExecCDO)) continue;
		FGameplayEffectCustomExecutionParameters ExecutionParams(EffectSpecRead, CurExecDef.CalculationModifiers, LASC, CurExecDef.PassedInTags, ActiveEffect->PredictionKey);
		FGameplayEffectCustomExecutionOutput ExecutionOutput;
		ExecCDO->Execute(ExecutionParams, ExecutionOutput);
		bRunConditionalEffects = ExecutionOutput.ShouldTriggerConditionalGameplayEffects();

		const bool bApplyStackCountToEmittedMods = !ExecutionOutput.IsStackCountHandledManually();
		const int32 SpecStackCount = EffectSpec.GetStackCount();

		TArray<FGameplayModifierEvaluatedData>& OutModifiers = ExecutionOutput.GetOutputModifiersRef();
		for (FGameplayModifierEvaluatedData & OutModifier : OutModifiers)
		{
			if (bApplyStackCountToEmittedMods && SpecStackCount > 1)
			{
				OutModifier.Magnitude = GameplayEffectUtilities::ComputeStackedModifierMagnitude(OutModifier.Magnitude, SpecStackCount, OutModifier.ModifierOp);
			}
			ExecutionsValue += OutModifier.Magnitude;
		}
	}
	return ExecutionsValue;
}

void UNeonGameplayAbility_ItemQuickRecover::DoSimulationEpHud()
{
	ALyraCharacter* LChara = GetLyraCharacterFromActorInfo();
	if (!IsValid(LChara)) return;
	ULyraAbilitySystemComponent* LASC = LChara->GetLyraAbilitySystemComponent();
	if (!IsValid(LASC)) return;
	const FActiveGameplayEffect* ActiveEffect = LASC->GetActiveGameplayEffect(GE_Energy_Recovery_Handler);
	if (!ActiveEffect) return;
	bool ExecutePeriodic = ActiveEffect->Spec.Def->bExecutePeriodicEffectOnApplication;
	float Duration = ActiveEffect->GetDuration();
	float Period = ActiveEffect->GetPeriod();
	float ModifiersValue = GetAttributeGEModifiersValue(ULyraHealthSet::GetEnergyAttribute(), LASC, ActiveEffect);
	float ExecutionsValue = GetGEExecutionsValue(LASC, ActiveEffect);
	float PeriodValue = ModifiersValue + ExecutionsValue;
	float TagetValue = (int32(ExecutePeriodic) + Duration / Period) * PeriodValue;
	float t = Duration - FMath::Fmod(Duration, Period);
	float Speed = t > 0 ? (TagetValue / t) : TagetValue;
	ULyraHealthComponent* LHComp = LChara->GetHealthComponent();
	if (!IsValid(LHComp)) return;
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (!IsValid(GlobalSettings)) return;
	LHComp->NotifyPlayRecoveryHud(GlobalSettings->MessageTag_Hud_PlayEP, FCString::Atoi(*GE_Energy_Recovery_Handler.ToString()), TagetValue, Speed);
}
