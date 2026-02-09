// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonGameplayAbility_Fatigue.h"
#include "Engine/CurveTable.h"
#include "Engine/World.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "GameplayEffectExecutionCalculation.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_Fatigue)

bool UNeonGameplayAbility_Fatigue::OnTick(float DeltaTime)
{
	if (!Super::OnTick(DeltaTime)) return false;
	if (NoCostCume >= NoCostStartRecoveryTime)
	{
		StartRecoveryEnergy();
		return false;
	}
	NoCostCume += DeltaTime;
	return true;
}

void UNeonGameplayAbility_Fatigue::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (!HasAuthority(&CurrentActivationInfo)) return;
	StartTick();
	RegisterEnergyChangedEvent();
	if (EnergyCurveTable)
	{
		FCurveTableRowHandle CurveTableHandle;
		CurveTableHandle.CurveTable = EnergyCurveTable;
		CurveTableHandle.RowName = FName("EnergyRecoverDelayTime");
		CurveTableHandle.Eval(1.0, &NoCostStartRecoveryTime, FString(""));
		CurveTableHandle.RowName = FName("OutFatigueLimit");
		CurveTableHandle.Eval(1.0, &OutFatigueLimit, FString(""));
	}
	NoCostCume = 0;
}

void UNeonGameplayAbility_Fatigue::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	UnRegisterEnergyChangedEvent();
	EndTick();
	StopRecoveryEnergy();
}

void UNeonGameplayAbility_Fatigue::RegisterEnergyChangedEvent()
{
	if (HasRegister) return;
	ALyraCharacter* LChara = GetLyraCharacterFromActorInfo();
	if (!IsValid(LChara)) return;
	ULyraHealthComponent* LHComp = ULyraHealthComponent::FindHealthComponent(LChara);
	if (!IsValid(LHComp)) return;
	LHComp->OnEnergyChanged.AddDynamic(this, &UNeonGameplayAbility_Fatigue::OnEnergyChangedEvent);
	ULyraAbilitySystemComponent* LASC = LChara->GetLyraAbilitySystemComponent();
	if (!IsValid(LASC)) return;
	for (auto& i : StopRecoverTags)
	{
		TagHandles.Add(LASC->RegisterGameplayTagEvent(i, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::OnAffectTagChange));
	}
	HasRegister = true;
}

void UNeonGameplayAbility_Fatigue::UnRegisterEnergyChangedEvent()
{
	ALyraCharacter* LChara = GetLyraCharacterFromActorInfo();
	if (!IsValid(LChara)) return;
	ULyraHealthComponent* LHComp = ULyraHealthComponent::FindHealthComponent(LChara);
	if (!IsValid(LHComp)) return;
	LHComp->OnEnergyChanged.RemoveDynamic(this, &UNeonGameplayAbility_Fatigue::OnEnergyChangedEvent);
	ULyraAbilitySystemComponent* LASC = LChara->GetLyraAbilitySystemComponent();
	if (!IsValid(LASC)) return;
	for (int32 i = 0; i < StopRecoverTags.Num(); i++)
	{
		if (!TagHandles.IsValidIndex(i)) continue;
		LASC->UnregisterGameplayTagEvent(TagHandles[i], StopRecoverTags[i], EGameplayTagEventType::NewOrRemoved);
	}
	TagHandles.Empty();
	HasRegister = false;
}

void UNeonGameplayAbility_Fatigue::OnEnergyChangedEvent(ULyraHealthComponent* HealthComponent, float OldValue, float NewValue, AActor* Instigator)
{
	if (FMath::IsNearlyZero(NewValue, UE_KINDA_SMALL_NUMBER) && FMath::IsNearlyEqual(OldValue, NewValue, UE_KINDA_SMALL_NUMBER))
	{
		NoCostCume = 0;
	}
	if (NewValue < OldValue || NewValue >= OutFatigueLimit)
	{
		K2_EndAbility();
	}
}

void UNeonGameplayAbility_Fatigue::OnAffectTagChange(const FGameplayTag Tag, int32 IsAdd)
{
	NoCostCume = 0;
	if (IsAdd)
	{
		EndEnergyRecoveryTick();
	}
	else
	{
		StartEnergyRecoveryTick();
	}
}

void UNeonGameplayAbility_Fatigue::StartRecoveryEnergy()
{
	if (!GE_Energy_Recovery_Handler.IsValid())
	{
		GE_Energy_Recovery_Handler = BP_ApplyGameplayEffectToOwner(EnergyRecoveryGameplayEffectClass, 3, 1);
	}
}

void UNeonGameplayAbility_Fatigue::StopRecoveryEnergy()
{
	if (GE_Energy_Recovery_Handler.IsValid())
	{
		BP_RemoveGameplayEffectFromOwnerWithHandle(GE_Energy_Recovery_Handler, -1);
		GE_Energy_Recovery_Handler.Invalidate();
	}
}

void UNeonGameplayAbility_Fatigue::StartEnergyRecoveryTick()
{
	if (!HasTick)
	{
		StartTick();
		HasTick = true;
	}
}

void UNeonGameplayAbility_Fatigue::EndEnergyRecoveryTick()
{
	EndTick();
	HasTick = false;
}


void UNeonGameplayAbility_Fatigue::DoSimulationEpHud(const FActiveGameplayEffectHandle& EffectHandle)
{
	ALyraCharacter* LChara = GetLyraCharacterFromActorInfo();
	if (!IsValid(LChara)) return;
	ULyraAbilitySystemComponent* LASC = LChara->GetLyraAbilitySystemComponent();
	if (!IsValid(LASC)) return;
	const FActiveGameplayEffect* ActiveEffect = LASC->GetActiveGameplayEffect(EffectHandle);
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
	LHComp->NotifyPlayRecoveryHud(GlobalSettings->MessageTag_Hud_PlayEP, FCString::Atoi(*EffectHandle.ToString()), TagetValue, Speed);
}

void UNeonGameplayAbility_Fatigue::StopSimulationEpHud(const FActiveGameplayEffectHandle& EffectHandle)
{
	ALyraCharacter* LChara = GetLyraCharacterFromActorInfo();
	if (!IsValid(LChara)) return;
	ULyraAbilitySystemComponent* LASC = LChara->GetLyraAbilitySystemComponent();
	if (!IsValid(LASC)) return;
	const FActiveGameplayEffect* ActiveEffect = LASC->GetActiveGameplayEffect(EffectHandle);
	if (!ActiveEffect) return;
	UWorld* World = GetWorld();
	if (!IsValid(World)) return;
	bool ExecutePeriodic = ActiveEffect->Spec.Def->bExecutePeriodicEffectOnApplication;
	float Duration = ActiveEffect->GetDuration();
	float RemainingTime = ActiveEffect->GetTimeRemaining(World->GetTimeSeconds());
	float Period = ActiveEffect->GetPeriod();
	float ModifiersValue = GetAttributeGEModifiersValue(ULyraHealthSet::GetEnergyAttribute(), LASC, ActiveEffect);
	float ExecutionsValue = GetGEExecutionsValue(LASC, ActiveEffect);
	float PeriodValue = ModifiersValue + ExecutionsValue;
	float TagetValue = (int32(ExecutePeriodic) + (Duration - RemainingTime) / Period) * PeriodValue;
	ULyraHealthComponent* LHComp = LChara->GetHealthComponent();
	if (!IsValid(LHComp)) return;
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (!IsValid(GlobalSettings)) return;
	LHComp->NotifyEndPlayRecoveryHud(GlobalSettings->MessageTag_Hud_PlayEP, FCString::Atoi(*EffectHandle.ToString()), TagetValue);
}

float UNeonGameplayAbility_Fatigue::GetAttributeGEModifiersValue(const FGameplayAttribute& Attribute, ULyraAbilitySystemComponent* LASC, const FActiveGameplayEffect* ActiveEffect)
{
	float ModifiersValue{ 0.f };
	if (!IsValid(LASC) || !ActiveEffect) return ModifiersValue;

	const FGameplayEffectSpec &EffectSpec = ActiveEffect->Spec;

	for (int32 ModIdx = 0; ModIdx < EffectSpec.Modifiers.Num(); ++ModIdx)
	{
		const FGameplayModifierInfo &ModDef = EffectSpec.Def->Modifiers[ModIdx];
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

float UNeonGameplayAbility_Fatigue::GetGEExecutionsValue(ULyraAbilitySystemComponent* LASC, const FActiveGameplayEffect* ActiveEffect)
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
		for (FGameplayModifierEvaluatedData& OutModifier : OutModifiers)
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