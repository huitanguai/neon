// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraHealthSet.h"
#include "AbilitySystem/Attributes/LyraAttributeSet.h"
#include "LyraGameplayTags.h"
#include "Net/UnrealNetwork.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameplayEffectExtension.h"
#include "Messages/LyraVerbMessage.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/Controller.h"
#include "LyraLogChannels.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerState.h"
#include "GameplayTagContainer.h"
#include "Character/LyraHealthComponent.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraHealthSet)

TAutoConsoleVariable<int32> CvarnUnlimitEnergy(
	TEXT("Player.UnlimitEnergy"),
	0,
	TEXT("无限精力 关:0:开: > 0"),
	ECVF_Default
);


UE_DEFINE_GAMEPLAY_TAG(TAG_Gameplay_Damage, "Gameplay.Damage");
UE_DEFINE_GAMEPLAY_TAG(TAG_Gameplay_DamageImmunity, "Gameplay.DamageImmunity");
UE_DEFINE_GAMEPLAY_TAG(TAG_Gameplay_DamageSelfDestruct, "Gameplay.Damage.SelfDestruct");
UE_DEFINE_GAMEPLAY_TAG(TAG_Gameplay_FellOutOfWorld, "Gameplay.Damage.FellOutOfWorld");
UE_DEFINE_GAMEPLAY_TAG(TAG_Lyra_Damage_Message, "Lyra.Damage.Message");

ULyraHealthSet::ULyraHealthSet()
	: Health(100.0f)
	  , MaxHealth(100.0f)
	  , MaxEnergyCount(2), EnergyMax(100.f)
	  , DownedHealth(100.0f), MaxDownedHealth(100.0f)
	  , MiasmaDefence(100.0f), MaxMiasmaDefence(100.0f)
{
	bOutOfHealth = false;
	MaxHealthBeforeAttributeChange = 0.0f;
	HealthBeforeAttributeChange = 0.0f;

	bOutOfMiasmaDefence = false;
	MaxMiasmaDefenceBeforeAttributeChange = 0.0f;
	MiasmaDefenceBeforeAttributeChange = 0.0f;

	bOutOfDownedHealth = false;
	MaxDownedHealthBeforeAttributeChange = 0.0f;
	DownedHealthBeforeAttributeChange = 0.0f;
}

void ULyraHealthSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(ULyraHealthSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULyraHealthSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULyraHealthSet, EnergyCount, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(ULyraHealthSet, MaxEnergyCount, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(ULyraHealthSet, Energy, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(ULyraHealthSet, EnergyMax, COND_None, REPNOTIFY_OnChanged);
	//御瘴值
	DOREPLIFETIME_CONDITION_NOTIFY(ULyraHealthSet, MiasmaDefence, COND_None, REPNOTIFY_OnChanged);
	DOREPLIFETIME_CONDITION_NOTIFY(ULyraHealthSet, MaxMiasmaDefence, COND_None, REPNOTIFY_OnChanged);
	// Downed
	DOREPLIFETIME_CONDITION_NOTIFY(ULyraHealthSet, DownedHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULyraHealthSet, MaxDownedHealth, COND_None, REPNOTIFY_Always);
}

void ULyraHealthSet::OnRep_Health(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULyraHealthSet, Health, OldValue);

	// Call the change callback, but without an instigator
	// This could be changed to an explicit RPC in the future
	// These events on the client should not be changing attributes

	const float CurrentHealth = GetHealth();
	const float EstimatedMagnitude = CurrentHealth - OldValue.GetCurrentValue();

	OnHealthChanged.Broadcast(nullptr, nullptr, nullptr, EstimatedMagnitude, OldValue.GetCurrentValue(), CurrentHealth);

	if (!bOutOfHealth && CurrentHealth <= 0.0f)
	{
		OnOutOfHealth.Broadcast(nullptr, nullptr, nullptr, EstimatedMagnitude, OldValue.GetCurrentValue(), CurrentHealth);
	}

	bOutOfHealth = (CurrentHealth <= 0.0f);
}

void ULyraHealthSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULyraHealthSet, MaxHealth, OldValue);

	// Call the change callback, but without an instigator
	// This could be changed to an explicit RPC in the future
	OnMaxHealthChanged.Broadcast(nullptr, nullptr, nullptr, GetMaxHealth() - OldValue.GetCurrentValue(), OldValue.GetCurrentValue(), GetMaxHealth());
}

void ULyraHealthSet::OnRep_EnergyCount(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULyraHealthSet, EnergyCount, OldValue);
	OnEnergyCountChanged.Broadcast(nullptr, nullptr, nullptr, 0.f, OldValue.GetCurrentValue(), GetEnergyCount());
}

void ULyraHealthSet::OnRep_MaxEnergyCount(const FGameplayAttributeData& OldValue)
{
}

void ULyraHealthSet::OnRep_Energy(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULyraHealthSet, Energy, OldValue);
	OnEnergyChanged.Broadcast(nullptr, nullptr, nullptr, 0.f, OldValue.GetCurrentValue(), GetEnergy());
}

void ULyraHealthSet::OnRep_EnergyMax(const FGameplayAttributeData& OldValue)
{
}

void ULyraHealthSet::OnRep_MaxMoveSpeed(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULyraHealthSet, MaxMoveSpeed, OldValue);
	OnMaxMoveSpeedChanged.Broadcast(nullptr, nullptr, nullptr, 0.f, OldValue.GetCurrentValue(), GetMaxMoveSpeed());
}

void ULyraHealthSet::OnRep_DownedHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULyraHealthSet, DownedHealth, OldValue);

	const float CurrentDowned = GetDownedHealth();
	const float EstimatedMagnitude = CurrentDowned - OldValue.GetCurrentValue();
	OnDownedHealthChanged.Broadcast(nullptr, nullptr, nullptr, EstimatedMagnitude, OldValue.GetCurrentValue(), CurrentDowned);

	if (!bOutOfDownedHealth && CurrentDowned <= 0.0f)
	{
		OnOutOfDownedHealth.Broadcast(nullptr, nullptr, nullptr, EstimatedMagnitude, OldValue.GetCurrentValue(), CurrentDowned);
	}

	bOutOfDownedHealth = (CurrentDowned <= 0.0f);
}

void ULyraHealthSet::OnRep_MaxDownedHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULyraHealthSet, MaxDownedHealth, OldValue);
	OnMaxDownedHealthChanged.Broadcast(nullptr, nullptr, nullptr, GetMaxDownedHealth() - OldValue.GetCurrentValue(), OldValue.GetCurrentValue(), GetMaxDownedHealth());
}

void ULyraHealthSet::OnRep_MiasmaDefence(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULyraHealthSet, MiasmaDefence, OldValue);
	OnMiasmaDefenceChanged.Broadcast(nullptr, nullptr, nullptr, 0.f, OldValue.GetCurrentValue(), GetMiasmaDefence());
}

void ULyraHealthSet::OnRep_MaxMiasmaDefence(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULyraHealthSet, MaxMiasmaDefence, OldValue);
}

bool ULyraHealthSet::PreGameplayEffectExecute(FGameplayEffectModCallbackData& Data)
{
	if (!Super::PreGameplayEffectExecute(Data))
	{
		return false;
	}

	// Handle modifying incoming normal damage
	if (Data.EvaluatedData.Attribute == GetDamageAttribute())
	{
		if (Data.EvaluatedData.Magnitude > 0.0f)
		{
			const bool bIsDamageFromSelfDestruct = Data.EffectSpec.GetDynamicAssetTags().HasTagExact(TAG_Gameplay_DamageSelfDestruct);

			if (Data.Target.HasMatchingGameplayTag(TAG_Gameplay_DamageImmunity) && !bIsDamageFromSelfDestruct)
			{
				// Do not take away any health.
				Data.EvaluatedData.Magnitude = 0.0f;
				return false;
			}

#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
			// Check GodMode cheat, unlimited health is checked below
			if (Data.Target.HasMatchingGameplayTag(LyraGameplayTags::Cheat_GodMode) && !bIsDamageFromSelfDestruct)
			{
				// Do not take away any health.
				Data.EvaluatedData.Magnitude = 0.0f;
				return false;
			}
#endif // #if !UE_BUILD_SHIPPING
		}
	}
	else if (Data.EvaluatedData.Attribute == GetEnergyAttribute())
	{
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
		if (Data.EvaluatedData.Magnitude < 0.0f && CvarnUnlimitEnergy.GetValueOnGameThread() > 0)
		{
			return false;
		}
#endif
	}

	// Save the current health
	HealthBeforeAttributeChange = GetHealth();
	MaxHealthBeforeAttributeChange = GetMaxHealth();
	EnergyCountBeforeAttributeChange = GetEnergyCount();
	EnergyBeforeAttributeChange = GetEnergy();
	//御瘴值
	MiasmaDefenceBeforeAttributeChange = GetMiasmaDefence();
	MaxMiasmaDefenceBeforeAttributeChange = GetMaxMiasmaDefence();

	DownedHealthBeforeAttributeChange = GetDownedHealth();
	MaxDownedHealthBeforeAttributeChange = GetMaxDownedHealth();

	return true;
}

void ULyraHealthSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	const bool bIsDamageFromSelfDestruct = Data.EffectSpec.GetDynamicAssetTags().HasTagExact(TAG_Gameplay_DamageSelfDestruct);
	float MinimumHealth = 0.0f;

#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
	// Godmode and unlimited health stop death unless it's a self destruct
	if (!bIsDamageFromSelfDestruct &&
		(Data.Target.HasMatchingGameplayTag(LyraGameplayTags::Cheat_GodMode) || Data.Target.HasMatchingGameplayTag(LyraGameplayTags::Cheat_UnlimitedHealth)))
	{
		MinimumHealth = 1.0f;
	}
#endif // #if !UE_BUILD_SHIPPING

	float MinimumMiasma = 0.0f;

	const FGameplayEffectContextHandle& EffectContext = Data.EffectSpec.GetEffectContext();
	AActor* Instigator = EffectContext.GetOriginalInstigator();
	AActor* Causer = EffectContext.GetEffectCauser();

	if (Data.EvaluatedData.Attribute == GetDamageAttribute())
	{
		// Send a standardized verb message that other systems can observe
		if (Data.EvaluatedData.Magnitude > 0.0f)
		{
			FLyraVerbMessage Message;
			Message.Verb = TAG_Lyra_Damage_Message;
			Message.Instigator = Data.EffectSpec.GetEffectContext().GetEffectCauser();
			Message.InstigatorTags = *Data.EffectSpec.CapturedSourceTags.GetAggregatedTags();
			Message.Target = GetOwningActor();
			Message.TargetTags = *Data.EffectSpec.CapturedTargetTags.GetAggregatedTags();
			//@TODO: Fill out context tags, and any non-ability-system source/instigator tags
			//@TODO: Determine if it's an opposing team kill, self-own, team kill, etc...
			Message.Magnitude = Data.EvaluatedData.Magnitude;

			UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(GetWorld());
			MessageSystem.BroadcastMessage(Message.Verb, Message);
		}

		NEON_UE_LOG(this, LogNeonSettleStat, Log, TEXT("Before Total Health: %f, Total Damage: %f"), GetHealth(), GetDamage());
		// Convert into -Health and then clamp
		SetHealth(FMath::Clamp(GetHealth() - GetDamage(), MinimumHealth, GetMaxHealth()));
		NEON_UE_LOG(this, LogNeonSettleStat, Log, TEXT("After Total Health: %f"), GetHealth());
		SetDamage(0.0f);
		NEON_UE_LOG(this, LogNeonSettleStat, Log, TEXT("<================================> Single Damage Calculate end <===========================================>"));
	}
	else if (Data.EvaluatedData.Attribute == GetHealingAttribute())
	{
		if (!IsOwnerDowned())
		{
			SetHealth(FMath::Clamp(GetHealth() + GetHealing(), MinimumHealth, GetMaxHealth()));
		}
		SetHealing(0.0f);

		// 统计恢复量
		const ALyraCharacter* CauserCharacter = Cast<ALyraCharacter>(Causer);
		if (IsValid(CauserCharacter) && IsValid(CauserCharacter->Controller))
		{
			if (ALyraPlayerState* CauserState = Cast<ALyraPlayerState>(CauserCharacter->Controller->PlayerState.Get()))
			{
				float Value = GetHealth() - HealthBeforeAttributeChange;
				Value = FMath::Max(0, Value);
				CauserState->CountWholeGameHealing(Value);
			}
		}
	}
	else if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		// Clamp and fall into out of health handling below
		SetHealth(FMath::Clamp(GetHealth(), MinimumHealth, GetMaxHealth()));
	}
	else if (Data.EvaluatedData.Attribute == GetDownedHealthAttribute())
	{
		// Clamp and fire downed events
		SetDownedHealth(FMath::Clamp(GetDownedHealth(), 0.0f, GetMaxDownedHealth()));
	}
	else if (Data.EvaluatedData.Attribute == GetMaxHealthAttribute())
	{
		// TODO clamp current health?

		// Notify on any requested max health changes
		OnMaxHealthChanged.Broadcast(Instigator, Causer, &Data.EffectSpec, Data.EvaluatedData.Magnitude, MaxHealthBeforeAttributeChange, GetMaxHealth());
	}
	else if (Data.EvaluatedData.Attribute == GetMaxDownedHealthAttribute())
	{
		OnMaxDownedHealthChanged.Broadcast(Instigator, Causer, &Data.EffectSpec, Data.EvaluatedData.Magnitude, MaxDownedHealthBeforeAttributeChange, GetMaxDownedHealth());
	}

	if (Data.EvaluatedData.Attribute == GetMiasmaDefenceAttribute())
	{
		float CurrentMiasmaDefence = GetMiasmaDefence();

		//暂时上限100，后续测试完成后改为 GetMaxMiasmaDefence()
		float ClampedMiasmaDefence = FMath::Clamp(CurrentMiasmaDefence, 0.0f, 100.0f);

		if (CurrentMiasmaDefence != ClampedMiasmaDefence)
		{
			SetMiasmaDefence(FMath::Clamp(GetMiasmaDefence(), MinimumMiasma, GetMaxMiasmaDefence()));
		}
	}

	// If health has actually changed activate callbacks
	if (GetHealth() != HealthBeforeAttributeChange)
	{
		OnHealthChanged.Broadcast(Instigator, Causer, &Data.EffectSpec, Data.EvaluatedData.Magnitude, HealthBeforeAttributeChange, GetHealth());
	}

	if ((GetHealth() <= 0.0f) && !bOutOfHealth)
	{
		OnOutOfHealth.Broadcast(Instigator, Causer, &Data.EffectSpec, Data.EvaluatedData.Magnitude, HealthBeforeAttributeChange, GetHealth());
	}

	if (GetEnergyCount() != EnergyCountBeforeAttributeChange)
	{
		OnEnergyCountChanged.Broadcast(Instigator, Causer, &Data.EffectSpec, Data.EvaluatedData.Magnitude, EnergyCountBeforeAttributeChange, GetEnergyCount());
	}
	float v = GetEnergy();
	if (GetEnergy() != EnergyBeforeAttributeChange)
	{
		OnEnergyChanged.Broadcast(Instigator, Causer, &Data.EffectSpec, Data.EvaluatedData.Magnitude, EnergyBeforeAttributeChange, GetEnergy());
	}

	// Check health again in case an event above changed it.
	bOutOfHealth = (GetHealth() <= 0.0f);

	if (GetDownedHealth() != DownedHealthBeforeAttributeChange)
	{
		OnDownedHealthChanged.Broadcast(Instigator, Causer, &Data.EffectSpec, Data.EvaluatedData.Magnitude, DownedHealthBeforeAttributeChange, GetDownedHealth());
	}
	if ((GetDownedHealth() <= 0.0f) && !bOutOfDownedHealth)
	{
		if (OnOutOfDownedHealth.IsBound())
		{
			OnOutOfDownedHealth.Broadcast(Instigator, Causer, &Data.EffectSpec, Data.EvaluatedData.Magnitude, DownedHealthBeforeAttributeChange, GetDownedHealth());
		}
	}
	bOutOfDownedHealth = (GetDownedHealth() <= 0.0f);

	if (GetMiasmaDefence() != MiasmaDefenceBeforeAttributeChange)
	{
		OnMiasmaDefenceChanged.Broadcast(Instigator, Causer, &Data.EffectSpec, Data.EvaluatedData.Magnitude, MiasmaDefenceBeforeAttributeChange, GetMiasmaDefence());
	}
	if ((GetMiasmaDefence() <= 0.0f) && !bOutOfMiasmaDefence)
	{
		if (OnOutOfMiasmaDefence.IsBound())
		{
			OnOutOfMiasmaDefence.Broadcast(Instigator, Causer, &Data.EffectSpec, Data.EvaluatedData.Magnitude, MiasmaDefenceBeforeAttributeChange, GetMiasmaDefence());
		}
	}
	bOutOfMiasmaDefence = (GetMiasmaDefence() <= 0.0f);
}

void ULyraHealthSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);

	ClampAttribute(Attribute, NewValue);
}

void ULyraHealthSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	ClampAttribute(Attribute, NewValue);
}

void ULyraHealthSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute == GetMaxHealthAttribute())
	{
		// Make sure current health is not greater than the new max health.
		if (GetHealth() > NewValue)
		{
			ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent();
			check(LyraASC);

			LyraASC->ApplyModToAttribute(GetHealthAttribute(), EGameplayModOp::Override, NewValue);
		}
	}
	else if (Attribute == GetMaxMiasmaDefenceAttribute())
	{
		if (GetMiasmaDefence() > NewValue)
		{
			ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent();
			check(LyraASC);

			LyraASC->ApplyModToAttribute(GetMiasmaDefenceAttribute(), EGameplayModOp::Override, NewValue);
		}
	}

	if (bOutOfHealth && (GetHealth() > 0.0f))
	{
		bOutOfHealth = false;
	}
	if (bOutOfMiasmaDefence && (GetMiasmaDefence() > 0.0f))
	{
		bOutOfMiasmaDefence = false;
	}
}

void ULyraHealthSet::ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const
{
	if (Attribute == GetHealthAttribute())
	{
		// Do not allow health to go negative or above max health.
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	else if (Attribute == GetMaxHealthAttribute())
	{
		// Do not allow max health to drop below 1.
		NewValue = FMath::Max(NewValue, 1.0f);
	}
	else if (Attribute == GetEnergyCountAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxEnergyCount());
	}
	else if (Attribute == GetEnergyAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetEnergyMax());
	}
	else if (Attribute == GetMiasmaDefenceAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxMiasmaDefence());
	}
	else if (Attribute == GetMaxMiasmaDefenceAttribute())
	{
		NewValue = FMath::Max(NewValue, 1.0f);
	}
	else if (Attribute == GetDownedHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxDownedHealth());
	}
	else if (Attribute == GetMaxDownedHealthAttribute())
	{
		NewValue = FMath::Max(NewValue, 1.0f);
	}
}

bool ULyraHealthSet::IsOwnerDowned() const
{
	ULyraAbilitySystemComponent* LyraASC = GetLyraAbilitySystemComponent();
	if (!LyraASC)
	{
		return false;
	}
	AActor* Avatar = LyraASC->GetAvatarActor();
	if (!Avatar)
	{
		return false;
	}
	ULyraHealthComponent* HC = ULyraHealthComponent::FindHealthComponent(Avatar);
	return HC ? HC->IsDowned() : false;
}
