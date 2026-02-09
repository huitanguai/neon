// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/LyraHealthComponent.h"
#include "LyraLogChannels.h"
#include "System/Asset/NeonAssetManager.h"
#include "System/LyraGameData.h"
#include "LyraGameplayTags.h"
#include "Net/UnrealNetwork.h"
#include "GameplayEffectExtension.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Messages/LyraVerbMessage.h"
#include "Messages/LyraVerbMessageHelpers.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/PlayerState.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "HAL/IConsoleManager.h"
#include "System/NeonDownedGlobalSettings.h"
#include "System/NeonDownedSettings.h"
#include "Engine/Engine.h"
#include "Player/LyraLocalPlayer.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "Player/LyraPlayerController.h"
#include "Tools/NeonLogSetting.h"
#include "Character/LyraCharacter.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraHealthComponent)

DEFINE_LOG_CATEGORY(LogNeonDowned);

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Lyra_Elimination_Message, "Lyra.Elimination.Message");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Lyra_RescueRequested_Message, "Lyra.RescueRequested.Message");

ULyraHealthComponent::ULyraHealthComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.bCanEverTick = true;

	SetIsReplicatedByDefault(true);

	AbilitySystemComponent = nullptr;
	HealthSet = nullptr;
	DeathState = ELyraDeathState::NotDead;
}

void ULyraHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ULyraHealthComponent, DeathState);
	DOREPLIFETIME(ULyraHealthComponent, RemainingDownCount);
	DOREPLIFETIME(ULyraHealthComponent, bIsDowned);
	DOREPLIFETIME(ULyraHealthComponent, RescuePercent);
	DOREPLIFETIME(ULyraHealthComponent, bRescueInProgress);
}

void ULyraHealthComponent::OnCharacterDeathStart()
{
}

void ULyraHealthComponent::OnCharacterDeathFinished()
{
	//UninitializeFromAbilitySystem();
}

void ULyraHealthComponent::OnCharacterRespawn()
{
	InitAttribute();
	ClearGameplayTags();
	AActor* Owner = GetOwner();
	check(Owner);
	Owner->ForceNetUpdate();
}

void ULyraHealthComponent::OnUnregister()
{
	UninitializeFromAbilitySystem();

	Super::OnUnregister();
}

void ULyraHealthComponent::InitializeWithAbilitySystem(ULyraAbilitySystemComponent* InASC)
{
	AActor* Owner = GetOwner();
	check(Owner);

	if (AbilitySystemComponent)
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("LyraHealthComponent: Health component for owner [%s] has already been initialized with an ability system."), *GetNameSafe(Owner));
		return;
	}

	AbilitySystemComponent = InASC;
	if (!AbilitySystemComponent)
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("LyraHealthComponent: Cannot initialize health component for owner [%s] with NULL ability system."), *GetNameSafe(Owner));
		return;
	}

	HealthSet = AbilitySystemComponent->GetSet<ULyraHealthSet>();
	if (!HealthSet)
	{
		NEON_UE_LOG(this, LogLyra, Error, TEXT("LyraHealthComponent: Cannot initialize health component for owner [%s] with NULL health set on the ability system."), *GetNameSafe(Owner));
		return;
	}

	// Register to listen for attribute changes.
	HealthSet->OnHealthChanged.AddUObject(this, &ThisClass::HandleHealthChanged);
	HealthSet->OnMaxHealthChanged.AddUObject(this, &ThisClass::HandleMaxHealthChanged);
	HealthSet->OnOutOfHealth.AddUObject(this, &ThisClass::HandleOutOfHealth);
	HealthSet->OnEnergyCountChanged.AddUObject(this, &ThisClass::HandleEnergyCountChanged);
	HealthSet->OnEnergyChanged.AddUObject(this, &ThisClass::HandleEnergyChanged);
	HealthSet->OnMiasmaDefenceChanged.AddUObject(this, &ThisClass::HandleMiasmaDefenceChanged);
	HealthSet->OnMaxMiasmaDefenceChanged.AddUObject(this, &ThisClass::HandleMaxMiasmaDefenceChanged);
	HealthSet->OnOutOfMiasmaDefence.AddUObject(this, &ThisClass::HandleOutOfMiasmaDefence);

	// Downed delegates
	HealthSet->OnDownedHealthChanged.AddUObject(this, &ThisClass::HandleDownedHealthChanged);
	HealthSet->OnOutOfDownedHealth.AddUObject(this, &ThisClass::HandleOutOfDownedHealth);

	// 后续再看这些属性配置是否放到其他地方，以免容易冲突
	AbilitySystemComponent->SetNumericAttributeBase(ULyraHealthSet::GetHealthAttribute(), HealthSet->GetMaxHealth());
	AbilitySystemComponent->SetNumericAttributeBase(ULyraHealthSet::GetMiasmaDefenceAttribute(), HealthSet->GetMaxMiasmaDefence());

	InitAttribute();
	ClearGameplayTags();

	Owner->ForceNetUpdate();
}

void ULyraHealthComponent::InitAttribute()
{

	// 初始化倒地生命值
	{
		const UNeonDownedSettings* DownedSettings = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
		const float MaxDownedHP = DownedSettings ? DownedSettings->MaxDownedHealth : HealthSet->GetMaxDownedHealth();
		AbilitySystemComponent->SetNumericAttributeBase(ULyraHealthSet::GetMaxDownedHealthAttribute(), MaxDownedHP);
		AbilitySystemComponent->SetNumericAttributeBase(ULyraHealthSet::GetDownedHealthAttribute(), MaxDownedHP);
	}

	// 重置倒地次数
	{
		const UNeonDownedSettings* DownedSettings = UNeonDownedGlobalSettings::Get()->DownedSettingsAsset.LoadSynchronous();
		RemainingDownCount = DownedSettings ? DownedSettings->DefaultDownCount : 0.f;
	}
	bIsDowned = false;
	LocalRescueTarget = nullptr;


	// 初始化本地放弃倒地能量条（不复制）
	InitializeGiveUpDownedEnergyFromSettings();

	//读取精力次数上限并设置
	bool isSuccess;
	float value = UAbilitySystemBlueprintLibrary::GetFloatAttributeFromAbilitySystemComponent(AbilitySystemComponent, ULyraHealthSet::GetMaxEnergyCountAttribute(), isSuccess);
	AbilitySystemComponent->SetNumericAttributeBase(ULyraHealthSet::GetMaxEnergyCountAttribute(), value);
	AbilitySystemComponent->SetNumericAttributeBase(ULyraHealthSet::GetEnergyCountAttribute(), HealthSet->GetMaxEnergyCount());

	//读取精力上限并设置
	value = UAbilitySystemBlueprintLibrary::GetFloatAttributeFromAbilitySystemComponent(AbilitySystemComponent, ULyraHealthSet::GetEnergyMaxAttribute(), isSuccess);
	AbilitySystemComponent->SetNumericAttributeBase(ULyraHealthSet::GetEnergyMaxAttribute(), value);
	AbilitySystemComponent->SetNumericAttributeBase(ULyraHealthSet::GetEnergyAttribute(), HealthSet->GetEnergyMax());

	//读取御瘴值上限并设置
	AbilitySystemComponent->SetNumericAttributeBase(ULyraHealthSet::GetMiasmaDefenceAttribute(), HealthSet->GetMaxMiasmaDefence());

	//Health 复活要重置
	AbilitySystemComponent->SetNumericAttributeBase(ULyraHealthSet::GetHealthAttribute(), HealthSet->GetMaxHealth());

	OnHealthChanged.Broadcast(this, HealthSet->GetHealth(), HealthSet->GetHealth(), nullptr);
	OnMaxHealthChanged.Broadcast(this, HealthSet->GetHealth(), HealthSet->GetHealth(), nullptr);
	OnEnergyCountChanged.Broadcast(this, HealthSet->GetEnergyCount(), HealthSet->GetEnergyCount(), nullptr);
	OnEnergyChanged.Broadcast(this, HealthSet->GetEnergy(), HealthSet->GetEnergy(), nullptr);
	OnMiasmaDefenceChanged.Broadcast(this, HealthSet->GetMiasmaDefence(), HealthSet->GetMiasmaDefence(), nullptr);
	OnMaxMiasmaDefenceChanged.Broadcast(this, HealthSet->GetMiasmaDefence(), HealthSet->GetMiasmaDefence(), nullptr);
	ELyraDeathState OldDeathState = DeathState;
	DeathState = ELyraDeathState::NotDead;
	if (IsNetMode(NM_Standalone))
	{
		OnRep_DeathState(OldDeathState);
	}
}



void ULyraHealthComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 倒地状态下且未按住时，按秒恢复能量
	if (!AbilitySystemComponent)
		return;

	if (bIsDowned)
	{
		if (bGiveUpDownedConsuming)
		{
			GiveUpDownedEnergy = GiveUpDownedEnergy - GiveUpDownedConsumeRate * DeltaTime;
		}
		else
		{
			if (GiveUpDownedEnergy < GiveUpDownedEnergyMax)
			{
				GiveUpDownedEnergy = FMath::Min(GiveUpDownedEnergyMax, GiveUpDownedEnergy + GiveUpDownedRecoveryRate * DeltaTime);
			}
		}

		if (!bPauseDownedDecay)
		{
			TickDownedDecay(DeltaTime);
		}

#if WITH_SERVER_CODE
		if (bRescueInProgress && GetOwner() && GetOwner()->HasAuthority())
		{
			TickRescueProgress(DeltaTime);
		}
#endif

		if (GiveUpDownedEnergy <= 0.0f)
		{
			UE_LOG(LogNeonDowned, Log, TEXT("%s GiveUpDownedEnergy<=0, requesting give-up death"), *GetNameSafe(GetOwner()));
			NotifyGiveUpDownedSucceededLocal();
			ServerRequestGiveUpDownedDeath();
		}
	}

	if (!bIsDowned)
	{
		// 客户端：周期性查找附近可救援队友（避免每帧执行）
		if (GFrameCounter % 3 == 0)
		{
			UpdateLocalRescueTarget();
		}
	}
}

void ULyraHealthComponent::UninitializeFromAbilitySystem()
{
	if (CVarNeonCharacterDestroy.GetValueOnAnyThread())
	{
		ClearGameplayTags();

		if (HealthSet)
		{
			HealthSet->OnHealthChanged.RemoveAll(this);
			HealthSet->OnMaxHealthChanged.RemoveAll(this);
			HealthSet->OnOutOfHealth.RemoveAll(this);
			HealthSet->OnOutOfMiasmaDefence.RemoveAll(this);
			HealthSet->OnDownedHealthChanged.RemoveAll(this);
			HealthSet->OnOutOfDownedHealth.RemoveAll(this);
		}

		HealthSet = nullptr;
		AbilitySystemComponent = nullptr;
	}
}

void ULyraHealthComponent::ClearGameplayTags()
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->SetLooseGameplayTagCount(LyraGameplayTags::Status_Death_Dying, 0);
		AbilitySystemComponent->SetLooseGameplayTagCount(LyraGameplayTags::Status_Death_Dead, 0);
	}
}

float ULyraHealthComponent::GetHealth() const
{
	return (HealthSet ? HealthSet->GetHealth() : 0.0f);
}

float ULyraHealthComponent::GetMaxHealth() const
{
	return (HealthSet ? HealthSet->GetMaxHealth() : 0.0f);
}

float ULyraHealthComponent::GetEnergyCount() const
{
	return (HealthSet ? HealthSet->GetEnergyCount() : 0.0f);
}

float ULyraHealthComponent::GetMaxEnergyCount() const
{
	return (HealthSet ? HealthSet->GetMaxEnergyCount() : 0.0f);
}

float ULyraHealthComponent::GetEnergy() const
{
	return (HealthSet ? HealthSet->GetEnergy() : 0.0f);
}

float ULyraHealthComponent::GetEnergyMax() const
{
	return (HealthSet ? HealthSet->GetEnergyMax() : 0.0f);
}

void ULyraHealthComponent::AddEnergy(float DiffEnergy)
{
	if (nullptr != HealthSet)
	{
		float TmpEnergy = HealthSet->GetEnergy();
		if (DiffEnergy <= 0.f)
		{
#if !UE_BUILD_SHIPPING || ENABLE_GM_IN_SHIPPING
			if (CvarnUnlimitEnergy.GetValueOnGameThread() > 0)
			{
				return;
			}
#endif
			TmpEnergy += DiffEnergy;
			if (TmpEnergy <= 0.f)
			{
				TmpEnergy = 0.f;
			}
		}
		else
		{
			TmpEnergy += DiffEnergy;
			if (TmpEnergy >= HealthSet->GetEnergyMax())
			{
				TmpEnergy = HealthSet->GetEnergyMax();
			}
		}
		const ULyraHealthSet* TmpLyraHealthSet = HealthSet;

		float OldValue = TmpLyraHealthSet->GetEnergy();
		const_cast<ULyraHealthSet*>(TmpLyraHealthSet)->SetEnergy(TmpEnergy);
		float NewValue = TmpLyraHealthSet->GetEnergy();
		OnEnergyChanged.Broadcast(this, OldValue, NewValue, GetOwner());
	}
}

void ULyraHealthComponent::AddHealth(float DiffHealth, AActor* DamageInstigator, AActor* DamageCauser)
{
	if (!HealthSet)
	{
		return;
	}

	const ULyraHealthSet* TmpLyraHealthSet = HealthSet;
	const float OldValue = TmpLyraHealthSet->GetHealth();
	const float NewHealth = FMath::Clamp(OldValue + DiffHealth, 0.f, TmpLyraHealthSet->GetMaxHealth());

	const_cast<ULyraHealthSet*>(TmpLyraHealthSet)->SetHealth(NewHealth);
	const float NewValue = TmpLyraHealthSet->GetHealth();
	OnHealthChanged.Broadcast(this, OldValue, NewValue, GetOwner());

	if (NewHealth <= 0.f)
	{
		HandleOutOfHealth(DamageInstigator, DamageCauser, nullptr, DiffHealth, OldValue, NewHealth);
	}
}

float ULyraHealthComponent::GetHealthNormalized() const
{
	if (HealthSet)
	{
		const float Health = HealthSet->GetHealth();
		const float MaxHealth = HealthSet->GetMaxHealth();

		return ((MaxHealth > 0.0f) ? (Health / MaxHealth) : 0.0f);
	}

	return 0.0f;
}

float ULyraHealthComponent::GetMiasmaDefence() const
{
	return (HealthSet ? HealthSet->GetMiasmaDefence() : 0.0f);
}

float ULyraHealthComponent::GetMaxMiasmaDefence() const
{
	return (HealthSet ? HealthSet->GetMaxMiasmaDefence() : 0.0f);
}

float ULyraHealthComponent::GetMiasmaDefenceNormalized() const
{
	if (HealthSet)
	{
		const float Health = HealthSet->GetMiasmaDefence();
		const float MaxHealth = HealthSet->GetMaxMiasmaDefence();

		return ((MaxHealth > 0.0f) ? (Health / MaxHealth) : 0.0f);
	}
	return 0.0f;
}

void ULyraHealthComponent::HandleHealthChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{
	OnHealthChanged.Broadcast(this, OldValue, NewValue, DamageInstigator);
	FString GEName;
	if (DamageEffectSpec && DamageEffectSpec->Def)
	{
		GEName = DamageEffectSpec->Def->GetName();
	}
	NEON_UE_LOG(this, LogLyra, Log, TEXT("[DamageCalculation] %s HandleHealthChanged OldValue:%.2f, NewValue:%.2f, DamageInstigator:%s, GEName:%s"),
	       *GetNameSafe(GetOwner()), OldValue, NewValue, *GetNameSafe(DamageInstigator), *GEName);
}

void ULyraHealthComponent::HandleMaxHealthChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{
	OnMaxHealthChanged.Broadcast(this, OldValue, NewValue, DamageInstigator);
}

void ULyraHealthComponent::HandleOutOfHealth(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{
#if WITH_SERVER_CODE
	if (AbilitySystemComponent && DamageEffectSpec)
	{
		// 若启用倒地且有倒地次数，先进入倒地
		// 仅对玩家生效
		if (AActor* Target = AbilitySystemComponent->GetAvatarActor())
		{
			if (RemainingDownCount > 0 && !bIsDowned && UNeonBlueprintFunctionLibrary::IsPlayer(Target))
			{
				EnterDownedState(DamageInstigator, DamageEffectSpec, DamageMagnitude);
				return;
			}
		}


		// Send the "GameplayEvent.Death" gameplay event through the owner's ability system.  This can be used to trigger a death gameplay ability.
		{
			FGameplayEventData Payload;
			Payload.EventTag = LyraGameplayTags::GameplayEvent_Death;
			Payload.Instigator = DamageInstigator;
			Payload.Target = AbilitySystemComponent->GetAvatarActor();
			Payload.OptionalObject = DamageEffectSpec->Def;
			Payload.ContextHandle = DamageEffectSpec->GetEffectContext();
			Payload.InstigatorTags = *DamageEffectSpec->CapturedSourceTags.GetAggregatedTags();
			Payload.TargetTags = *DamageEffectSpec->CapturedTargetTags.GetAggregatedTags();
			Payload.EventMagnitude = DamageMagnitude;

			FScopedPredictionWindow NewScopedWindow(AbilitySystemComponent, true);
			AbilitySystemComponent->HandleGameplayEvent(Payload.EventTag, &Payload);
		}

		// Send a standardized verb message that other systems can observe
		{
			FLyraVerbMessage Message;
			Message.Verb = TAG_Lyra_Elimination_Message;
			Message.Instigator = DamageInstigator;
			Message.InstigatorTags = *DamageEffectSpec->CapturedSourceTags.GetAggregatedTags();
			Message.AvatarTarget = AbilitySystemComponent->GetAvatarActor();
			Message.Target = ULyraVerbMessageHelpers::GetPlayerStateFromObject(AbilitySystemComponent->GetAvatarActor());
			if (Message.Target == nullptr && AbilitySystemComponent->GetAvatarActor() != nullptr)
				Message.Target = AbilitySystemComponent->GetAvatarActor(); // 没有PS的AI
			Message.TargetTags = *DamageEffectSpec->CapturedTargetTags.GetAggregatedTags();
			//@TODO: Fill out context tags, and any non-ability-system source/instigator tags
			//@TODO: Determine if it's an opposing team kill, self-own, team kill, etc...

			UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(GetWorld());
			MessageSystem.BroadcastMessage(Message.Verb, Message);
		}

		//@TODO: assist messages (could compute from damage dealt elsewhere)?
	}

#endif // #if WITH_SERVER_CODE
}

void ULyraHealthComponent::HandleEnergyCountChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{
	OnEnergyCountChanged.Broadcast(this, OldValue, NewValue, DamageInstigator);
}

void ULyraHealthComponent::HandleEnergyChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{
	OnEnergyChanged.Broadcast(this, OldValue, NewValue, DamageInstigator);
}

void ULyraHealthComponent::HandleMiasmaDefenceChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue,
                                                      float NewValue)
{
	OnMiasmaDefenceChanged.Broadcast(this, OldValue, NewValue, DamageInstigator);
}

void ULyraHealthComponent::HandleMaxMiasmaDefenceChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue,
                                                         float NewValue)
{
	OnMaxMiasmaDefenceChanged.Broadcast(this, OldValue, NewValue, DamageInstigator);
}

void ULyraHealthComponent::HandleOutOfMiasmaDefence(AActor* DamageInstigator, AActor* DamageCauser,
                                                    const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue)
{
# if WITH_SERVER_CODE
	NEON_UE_LOG(this, LogLyra, Log, TEXT("HandleOutOfMiasmaDefence %s"), *DamageInstigator->GetName());
# endif
}


void ULyraHealthComponent::OnRep_DeathState(ELyraDeathState OldDeathState)
{
	const ELyraDeathState NewDeathState = DeathState;

	// Revert the death state for now since we rely on StartDeath and FinishDeath to change it.
	DeathState = OldDeathState;

	if (OldDeathState > NewDeathState && CVarNeonCharacterDestroy.GetValueOnAnyThread())
	{
		// The server is trying to set us back but we've already predicted past the server state.
		NEON_UE_LOG(this, LogLyra, Warning, TEXT("LyraHealthComponent: Predicted past server death state [%d] -> [%d] for owner [%s]."), (uint8)OldDeathState, (uint8)NewDeathState, *GetNameSafe(GetOwner()));
		return;
	}

	if (OldDeathState == ELyraDeathState::NotDead)
	{
		if (NewDeathState == ELyraDeathState::DeathStarted)
		{
			StartDeath();
		}
		else if (NewDeathState == ELyraDeathState::DeathFinished)
		{
			StartDeath();
			FinishDeath();
		}
		else
		{
			NEON_UE_LOG(this, LogLyra, Error, TEXT("LyraHealthComponent: Invalid death transition [%d] -> [%d] for owner [%s]."), (uint8)OldDeathState, (uint8)NewDeathState, *GetNameSafe(GetOwner()));
		}
	}
	else if (OldDeathState == ELyraDeathState::DeathStarted)
	{
		if (NewDeathState == ELyraDeathState::DeathFinished)
		{
			FinishDeath();
		}
		else
		{
			NEON_UE_LOG(this, LogLyra, Error, TEXT("LyraHealthComponent: Invalid death transition [%d] -> [%d] for owner [%s]."), (uint8)OldDeathState, (uint8)NewDeathState, *GetNameSafe(GetOwner()));
		}
	}
	else if (OldDeathState == ELyraDeathState::DeathFinished)
	{
		if (NewDeathState == ELyraDeathState::NotDead)
		{
			ReSpawn();
		}
		else
		{
			NEON_UE_LOG(this, LogLyra, Error, TEXT("LyraHealthComponent: Invalid death transition [%d] -> [%d] for owner [%s]."), (uint8)OldDeathState, (uint8)NewDeathState, *GetNameSafe(GetOwner()));
		}
	}

	ensureMsgf((DeathState == NewDeathState), TEXT("LyraHealthComponent: Death transition failed [%d] -> [%d] for owner [%s]."), (uint8)OldDeathState, (uint8)NewDeathState, *GetNameSafe(GetOwner()));
}

void ULyraHealthComponent::ReSpawn()
{
	ALyraCharacter* Owner = GetOwner<ALyraCharacter>();
	check(Owner);
	if (IsNetMode(NM_Client))
	{
		Owner->OnReSpawn();
	}
}

void ULyraHealthComponent::StartDeath()
{
	if (DeathState != ELyraDeathState::NotDead)
	{
		return;
	}

	DeathState = ELyraDeathState::DeathStarted;

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->SetLooseGameplayTagCount(LyraGameplayTags::Status_Death_Dying, 1);
	}

	AActor* Owner = GetOwner();
	check(Owner);

	OnDeathStarted.Broadcast(Owner);

	Owner->ForceNetUpdate();

	NEON_UE_LOG(this, LogLyra, Log, TEXT("[DamageCalculation] %s ULyraHealthComponent.StartDeath Enter"), *GetNameSafe(GetOwner()));
}

void ULyraHealthComponent::FinishDeath()
{
	if (DeathState != ELyraDeathState::DeathStarted)
	{
		return;
	}

	DeathState = ELyraDeathState::DeathFinished;

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->SetLooseGameplayTagCount(LyraGameplayTags::Status_Death_Dead, 1);
	}

	AActor* Owner = GetOwner();
	check(Owner);

	OnDeathFinished.Broadcast(Owner);

	Owner->ForceNetUpdate();

	NEON_UE_LOG(this, LogLyra, Log, TEXT("[DamageCalculation] %s ULyraHealthComponent.FinishDeath Enter"), *GetNameSafe(GetOwner()));
}

// TODO 逻辑移至受击组件中
void ULyraHealthComponent::DamageSelfDestruct(bool bFellOutOfWorld)
{
	if ((DeathState == ELyraDeathState::NotDead) && AbilitySystemComponent)
	{
		FNeonDamageContext DamageContext;
		DamageContext.Damage = GetMaxHealth();
		DamageContext.DamageTypeTag = FGameplayTag::RequestGameplayTag(TEXT("Damage.KillSelf"));
		DamageContext.Instigator = GetOwner();
		DamageContext.DamageCauser = GetOwner();
		FNeonDamageResult DamageResult = UNeonHitCommon::ApplyDamage(GetOwner(), DamageContext);

		NEON_UE_LOG(this, LogLyra, Log, TEXT("[DamageCalculation] %s ULyraHealthComponent.DamageSelfDestruct Enter"), *GetNameSafe(GetOwner()));

		if (DamageResult.bWasFatal)
		{
			return;
		}

		if (DeathState != ELyraDeathState::NotDead)
		{
			return;
		}
		//ensure(false);
		NEON_UE_LOG(this, LogLyra, Error, TEXT("LyraHealthComponent: DamageSelfDestruct failed for owner [%s]. DeathState is not NotDead."), *GetNameSafe(GetOwner()));

		const TSubclassOf<UGameplayEffect> DamageGE = UNeonAssetManager::GetSubclass(ULyraGameData::Get().DamageGameplayEffect_SetByCaller);
		if (!DamageGE)
		{
			NEON_UE_LOG(this, LogLyra, Error, TEXT("LyraHealthComponent: DamageSelfDestruct failed for owner [%s]. Unable to find gameplay effect [%s]."), *GetNameSafe(GetOwner()),
			       *ULyraGameData::Get().DamageGameplayEffect_SetByCaller.GetAssetName());
			return;
		}

		FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(DamageGE, 1.0f, AbilitySystemComponent->MakeEffectContext());
		FGameplayEffectSpec* Spec = SpecHandle.Data.Get();

		if (!Spec)
		{
			NEON_UE_LOG(this, LogLyra, Error, TEXT("LyraHealthComponent: DamageSelfDestruct failed for owner [%s]. Unable to make outgoing spec for [%s]."), *GetNameSafe(GetOwner()), *GetNameSafe(DamageGE));
			return;
		}

		Spec->AddDynamicAssetTag(TAG_Gameplay_DamageSelfDestruct);

		if (bFellOutOfWorld)
		{
			Spec->AddDynamicAssetTag(TAG_Gameplay_FellOutOfWorld);
		}

		const float DamageAmount = GetMaxHealth();

		Spec->SetSetByCallerMagnitude(LyraGameplayTags::SetByCaller_Damage, DamageAmount);
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*Spec);

		// 这里应该不需要再施加GE才对
		NEON_UE_LOG(this, LogLyra, Log, TEXT("[DamageCalculation] %s ULyraHealthComponent.DamageSelfDestruct Apply GE Enter"), *GetNameSafe(GetOwner()));
	}
}

void ULyraHealthComponent::NotifyPlayRecoveryHud_Implementation(const FGameplayTag& Tag, int32 Index, float TagetValue, float Speed)
{
	FNeonPlayRecoveryHudMessage PlayHPHudMessage{Index, true, TagetValue, Speed};
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetWorld());
	MessageSubsystem.BroadcastMessage(Tag, PlayHPHudMessage);
}

void ULyraHealthComponent::NotifyEndPlayRecoveryHud_Implementation(const FGameplayTag& Tag, int32 Index, float TagetValue)
{
	FNeonPlayRecoveryHudMessage PlayHPHudMessage{Index, false, TagetValue, 0.f};
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetWorld());
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	check(GlobalSettings);
	MessageSubsystem.BroadcastMessage(Tag, PlayHPHudMessage);
}
