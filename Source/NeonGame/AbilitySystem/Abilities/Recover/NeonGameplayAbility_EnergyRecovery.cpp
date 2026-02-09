// Copyright Epic Games, Inc. All Rights Reserved.


#include "NeonGameplayAbility_EnergyRecovery.h"
#include "Engine/CurveTable.h"
#include "Engine/World.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "GameplayEffectExecutionCalculation.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonGameplayAbility_EnergyRecovery)



bool UNeonGameplayAbility_EnergyRecovery::OnTick(float DeltaTime)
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

void UNeonGameplayAbility_EnergyRecovery::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (!HasAuthority(&CurrentActivationInfo)) return;
	RegisterEnergyChangedEvent();
	if (EnergyCurveTable)
	{
		FCurveTableRowHandle CurveTableHandle;
		CurveTableHandle.CurveTable = EnergyCurveTable;
		CurveTableHandle.RowName = FName("EnergyRecoverDelayTime");
		CurveTableHandle.Eval(1.0, &NoCostStartRecoveryTime, FString(""));
	}
}

void UNeonGameplayAbility_EnergyRecovery::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	if (!HasAuthority(&CurrentActivationInfo)) return;
	UnRegisterEnergyChangedEvent();
}


void UNeonGameplayAbility_EnergyRecovery::RegisterEnergyChangedEvent()
{
	if (HasRegister) return;
	ALyraCharacter* LChara = GetLyraCharacterFromActorInfo();
	if (!IsValid(LChara)) return;
	ULyraHealthComponent* LHComp = ULyraHealthComponent::FindHealthComponent(LChara);
	if (!IsValid(LHComp)) return;
	LHComp->OnEnergyChanged.AddDynamic(this, &UNeonGameplayAbility_EnergyRecovery::OnEnergyChangedEvent);
	ULyraAbilitySystemComponent* LASC = LChara->GetLyraAbilitySystemComponent();
	if (!IsValid(LASC)) return;
	//const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	//TagHandle = LASC->RegisterGameplayTagEvent(GlobalSettings->EventTag_Fatigue, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::OnAffectTagChange);
	for (auto& i : StopRecoverTags)
	{
		TagHandles.Add(LASC->RegisterGameplayTagEvent(i, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::OnAffectTagChange));
	}
	LChara->GetNeonCharacterState().NeonCharacterStateChange.AddDynamic(this, &ThisClass::OnCharacterStateChangeEvent);

	HasRegister = true;
}

void UNeonGameplayAbility_EnergyRecovery::UnRegisterEnergyChangedEvent()
{
	ALyraCharacter* LChara = GetLyraCharacterFromActorInfo();
	if (!IsValid(LChara)) return;
	ULyraHealthComponent* LHComp = ULyraHealthComponent::FindHealthComponent(LChara);
	if (!IsValid(LHComp)) return;
	LHComp->OnEnergyChanged.RemoveDynamic(this, &UNeonGameplayAbility_EnergyRecovery::OnEnergyChangedEvent);
	ULyraAbilitySystemComponent* LASC = LChara->GetLyraAbilitySystemComponent();
	if (!IsValid(LASC)) return;
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	for (int32 i = 0; i < StopRecoverTags.Num(); i++)
	{
		LASC->UnregisterGameplayTagEvent(TagHandles[i], StopRecoverTags[i], EGameplayTagEventType::NewOrRemoved);
	}
	LChara->GetNeonCharacterState().NeonCharacterStateChange.RemoveDynamic(this, &ThisClass::OnCharacterStateChangeEvent);
	TagHandles.Empty();
	HasRegister = false;
}

void UNeonGameplayAbility_EnergyRecovery::OnEnergyChangedEvent(ULyraHealthComponent* HealthComponent, float OldValue, float NewValue, AActor* Instigator)
{
	if (NewValue <= OldValue)
	{
		NoCostCume = 0.f;
		StopRecoveryEnergy();
		if (NewValue <= UE_KINDA_SMALL_NUMBER)
		{
			StartFatigue();
		}
		StartEnergyRecoveryTick();
	}
	else
	{
		ALyraCharacter* LChara = GetLyraCharacterFromActorInfo();
		if (!IsValid(LChara)) return;
		ULyraHealthComponent* LHComp = ULyraHealthComponent::FindHealthComponent(LChara);
		if (!IsValid(LHComp)) return;
		float EnergyMax = LHComp->GetEnergyMax();
		if (NewValue >= EnergyMax)
		{
			StopRecoveryEnergy();
		}
	}
}

void UNeonGameplayAbility_EnergyRecovery::OnAffectTagChange(const FGameplayTag Tag, int32 IsAdd)
{
	NoCostCume = 0;
	if (IsAdd)
	{
		EndEnergyRecoveryTick();
	}
	else
	{
		StartEnergyRecoveryTick();
		const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
		if (Tag == GlobalSettings->EventTag_Fatigue)
		{
			EndFatigue();
		}
	}
}

void UNeonGameplayAbility_EnergyRecovery::OnCharacterStateChangeEvent(ENeonCharacterState State, bool bValue)
{
	if (!CharacterStateCostEffect.Contains(State)) return;
	if (bValue)
	{
		if (!CharacterStateCostEffectHandle.Contains(State))
		{
			CharacterStateCostEffectHandle.Add(State, BP_ApplyGameplayEffectToOwner(EnergyRecoveryGameplayEffectClass, 1, 1));
			DoSimulationEpHud(CharacterStateCostEffectHandle[State]);
		}
	}
	else
	{
		if (CharacterStateCostEffectHandle.Contains(State) && CharacterStateCostEffectHandle[State].IsValid())
		{
			StopSimulationEpHud(CharacterStateCostEffectHandle[State]);
			BP_RemoveGameplayEffectFromOwnerWithHandle(CharacterStateCostEffectHandle[State], -1);
			CharacterStateCostEffectHandle[State].Invalidate();
			CharacterStateCostEffectHandle.Remove(State);
		}
	}
}


void UNeonGameplayAbility_EnergyRecovery::StartRecoveryEnergy()
{
	if (!GE_Energy_Recovery_Handler.IsValid())
	{
		GE_Energy_Recovery_Handler = BP_ApplyGameplayEffectToOwner(EnergyRecoveryGameplayEffectClass, 2, 1);
		DoSimulationEpHud(GE_Energy_Recovery_Handler);
	}
	EndEnergyRecoveryTick();
}

void UNeonGameplayAbility_EnergyRecovery::StopRecoveryEnergy()
{
	if (GE_Energy_Recovery_Handler.IsValid())
	{
		StopSimulationEpHud(GE_Energy_Recovery_Handler);
		BP_RemoveGameplayEffectFromOwnerWithHandle(GE_Energy_Recovery_Handler, -1);
		GE_Energy_Recovery_Handler.Invalidate();
	}
	EndEnergyRecoveryTick();
}

void UNeonGameplayAbility_EnergyRecovery::StartFatigue()
{
	ALyraCharacter*  LChara = GetLyraCharacterFromActorInfo();
	if (!IsValid(LChara)) return;
	ULyraAbilitySystemComponent*  LASC = LChara->GetLyraAbilitySystemComponent();
	if (!IsValid(LASC)) return;
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (LASC->HasMatchingGameplayTag(GlobalSettings->EventTag_Fatigue)) return;
	LASC->TryActivateAbilityByClass(FatigueAbilityClass);

	EndEnergyRecoveryTick();
}

void UNeonGameplayAbility_EnergyRecovery::EndFatigue()
{
	ALyraCharacter* LChara = GetLyraCharacterFromActorInfo();
	if (!IsValid(LChara)) return;
	ULyraHealthComponent* LHComp = ULyraHealthComponent::FindHealthComponent(LChara);
	if (!IsValid(LHComp)) return;
	float EnergyMax = LHComp->GetEnergyMax();
	float Value = LHComp->GetEnergy();
	if (Value >= EnergyMax) return;

	StartEnergyRecoveryTick();

}

void UNeonGameplayAbility_EnergyRecovery::StartEnergyRecoveryTick()
{
	if (!HasTick)
	{
		StartTick();
		HasTick = true;
	}
}

void UNeonGameplayAbility_EnergyRecovery::EndEnergyRecoveryTick()
{
	EndTick();
	HasTick = false;
}

void UNeonGameplayAbility_EnergyRecovery::DoSimulationEpHud(const FActiveGameplayEffectHandle& EffectHandle)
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

void UNeonGameplayAbility_EnergyRecovery::StopSimulationEpHud(const FActiveGameplayEffectHandle& EffectHandle)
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
	//float ModifiersValue = LASC->GetGameplayEffectMagnitude(EffectHandle, ULyraHealthSet::GetHealingAttribute());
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

float UNeonGameplayAbility_EnergyRecovery::GetAttributeGEModifiersValue(const FGameplayAttribute& Attribute, ULyraAbilitySystemComponent* LASC, const FActiveGameplayEffect* ActiveEffect)
{
	float ModifiersValue{ 0.f };
	if (!IsValid(LASC) || !ActiveEffect) return ModifiersValue;

	const FGameplayEffectSpec& EffectSpec = ActiveEffect->Spec;

	for (int32 ModIdx = 0; ModIdx < EffectSpec.Modifiers.Num(); ++ModIdx)
	{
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

float UNeonGameplayAbility_EnergyRecovery::GetGEExecutionsValue(ULyraAbilitySystemComponent* LASC, const FActiveGameplayEffect* ActiveEffect)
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



