// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/GameFrameworkComponent.h"
#include "AbilitySystem/NeonAbilitySystemListener.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "NeonGame/Character/CharacterCompHookInterface.h"
#include "LyraHealthComponent.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogNeonDowned, Log, All);

class ULyraHealthComponent;

class ULyraAbilitySystemComponent;
class ULyraHealthSet;
class AActor;
class UObject;
struct FFrame;
struct FGameplayEffectSpec;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLyraHealth_DeathEvent, AActor*, OwningActor);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FLyraHealth_AttributeChanged, ULyraHealthComponent*, HealthComponent, float, OldValue, float, NewValue, AActor*, Instigator);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLyraHealth_DownedEnded, ULyraHealthComponent*, HealthComponent);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLyraHealth_DownedStarted, ULyraHealthComponent*, HealthComponent);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLyraHealth_GiveUpSucceeded, ULyraHealthComponent*, HealthComponent);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLyraHealth_RescueRequested);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLyraHealth_RescueDragStarted, AActor*, RescuerActor);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLyraHealth_RescueDragEnded, AActor*, RescuerActor);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLyraHealth_RescueDragMovingChanged, AActor*, RescuerActor, bool, bMoving);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FLyraHealth_AttributeCostFail, ULyraHealthComponent*, HealthComponent, float, CurrentValue, float, RequiredValue, AActor*, Instigator);


/**
 * ELyraDeathState
 *
 *	Defines current state of death.
 */
UENUM(BlueprintType)
enum class ELyraDeathState : uint8
{
	NotDead = 0,
	DeathStarted,
	DeathFinished
};


USTRUCT(BlueprintType)
struct FNeonPlayRecoveryHudMessage
{
	GENERATED_BODY()

	int32 Index{0};
	bool IsPlay{true};
	float TagetValue{0.f};
	float Speed{0.f};
};

/**
 * ULyraHealthComponent
 *
 *	An actor component used to handle anything related to health.
 */
UCLASS(Blueprintable, Meta=(BlueprintSpawnableComponent))
class NEONGAME_API ULyraHealthComponent : public UGameFrameworkComponent, public INeonAbilitySystemListener, public ICharacterCompHookInterface
{
	GENERATED_BODY()

public:
	ULyraHealthComponent(const FObjectInitializer& ObjectInitializer);

	// Returns the health component if one exists on the specified actor.
	UFUNCTION(BlueprintPure, Category = "Lyra|Health")
	static ULyraHealthComponent* FindHealthComponent(const AActor* Actor) { return (Actor ? Actor->FindComponentByClass<ULyraHealthComponent>() : nullptr); }

	// Initialize the component using an ability system component.
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	virtual void InitializeWithAbilitySystem(ULyraAbilitySystemComponent* InASC) override;

	void InitAttribute();

	// Uninitialize the component, clearing any references to the ability system.
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	virtual void UninitializeFromAbilitySystem() override;

	// Tick for recovery in downed state
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Returns the current health value.
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetHealth() const;

	// Returns the current maximum health value.
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetMaxHealth() const;

	//获取精力次数
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetEnergyCount() const;

	//获取精力次数上限
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetMaxEnergyCount() const;

	//获取精力
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetEnergy() const;

	//获取精力上限
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetEnergyMax() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	void AddEnergy(float DiffEnergy);

	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	void AddHealth(float DiffHealth, AActor* DamageInstigator, AActor* DamageCauser);

	// Returns the current health in the range [0.0, 1.0].
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetHealthNormalized() const;

#pragma region 御瘴值

	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetMiasmaDefence() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetMaxMiasmaDefence() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	float GetMiasmaDefenceNormalized() const;

#pragma endregion

	UFUNCTION(BlueprintCallable, Category = "Lyra|Health")
	ELyraDeathState GetDeathState() const { return DeathState; }

	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Lyra|Health", Meta = (ExpandBoolAsExecs = "ReturnValue"))
	bool IsDeadOrDying() const { return (DeathState > ELyraDeathState::NotDead); }

	// Begins the death sequence for the owner.
	virtual void StartDeath();
	
	// Ends the death sequence for the owner.
	virtual void FinishDeath();

	// Applies enough damage to kill the owner.
	virtual void DamageSelfDestruct(bool bFellOutOfWorld = false);


	UFUNCTION(Client, Reliable)
	void NotifyPlayRecoveryHud(const FGameplayTag& Tag, int32 Index, float TagetValue, float Speed);

	UFUNCTION(Client, Reliable)
	void NotifyEndPlayRecoveryHud(const FGameplayTag& Tag, int32 Index, float TagetValue);

public:
	// Delegate fired when the health value has changed. This is called on the client but the instigator may not be valid
	UPROPERTY(BlueprintAssignable)
	FLyraHealth_AttributeChanged OnHealthChanged;

	// Delegate fired when the max health value has changed. This is called on the client but the instigator may not be valid
	UPROPERTY(BlueprintAssignable)
	FLyraHealth_AttributeChanged OnMaxHealthChanged;

	// Delegate fired when the death sequence has started.
	UPROPERTY(BlueprintAssignable)
	FLyraHealth_DeathEvent OnDeathStarted;
	
	// Delegate fired when the death sequence has finished.
	UPROPERTY(BlueprintAssignable)
	FLyraHealth_DeathEvent OnDeathFinished;

	//当精力次数改变时，触发委托
	UPROPERTY(BlueprintAssignable)
	FLyraHealth_AttributeChanged OnEnergyCountChanged;

	//当精力值改变时，触发委托
	UPROPERTY(BlueprintAssignable)
	FLyraHealth_AttributeChanged OnEnergyChanged;
	
	FLyraHealth_AttributeCostFail OnEnergyCostFail;

#pragma region 御瘴值
	//当御瘴值改变时，触发委托
	UPROPERTY(BlueprintAssignable)
	FLyraHealth_AttributeChanged OnMiasmaDefenceChanged;

	//当最大御瘴值改变时，触发委托
	UPROPERTY(BlueprintAssignable)
	FLyraHealth_AttributeChanged OnMaxMiasmaDefenceChanged;

#pragma endregion
	virtual void OnCharacterDeathStart() override;
	virtual void OnCharacterDeathFinished() override;
	virtual void OnCharacterRespawn() override;

protected:
	virtual void OnUnregister() override;

	void ClearGameplayTags();

	virtual void HandleHealthChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);
	virtual void HandleMaxHealthChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);
	virtual void HandleOutOfHealth(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);
	void HandleEnergyCountChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);
	void HandleEnergyChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);

#pragma region 御瘴值

	void HandleMiasmaDefenceChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);
	void HandleMaxMiasmaDefenceChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);
	void HandleOutOfMiasmaDefence(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);

#pragma endregion

	UFUNCTION()
	virtual void OnRep_DeathState(ELyraDeathState OldDeathState);
	void ReSpawn();

protected:
	// Ability system used by this component.
	UPROPERTY()
	TObjectPtr<ULyraAbilitySystemComponent> AbilitySystemComponent;

	// Health set used by this component.
	UPROPERTY()
	TObjectPtr<const ULyraHealthSet> HealthSet;

	// Replicated state used to handle dying.
	UPROPERTY(ReplicatedUsing = OnRep_DeathState)
	ELyraDeathState DeathState;

#pragma region Downed
public:
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health|Downed")
	bool IsDowned() const { return bIsDowned; }

	UFUNCTION(BlueprintCallable, Category = "Lyra|Health|Downed")
	float GetDownedHealth() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Health|Downed")
	float GetMaxDownedHealth() const;
	
	UFUNCTION(BlueprintCallable, Category = "Lyra|Health|Downed")
	float GetDownedDecayRate() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Health|Downed")
	float GetRescuePercent() const;

	UFUNCTION(BlueprintCallable, Category = "Lyra|Health|Downed")
	void ResetDownedStateOnRespawn();

	UPROPERTY(BlueprintAssignable)
	FLyraHealth_DownedEnded OnDownedEnded;
	UPROPERTY(BlueprintAssignable)
	FLyraHealth_DownedStarted OnDownedStarted;

	UPROPERTY(BlueprintAssignable)
	FLyraHealth_GiveUpSucceeded OnGiveUpDownedSucceeded;

	UPROPERTY(BlueprintAssignable)
	FLyraHealth_RescueRequested OnRescueRequested;

	UPROPERTY(BlueprintAssignable)
	FLyraHealth_RescueDragStarted OnRescueDragStarted;

	UPROPERTY(BlueprintAssignable)
	FLyraHealth_RescueDragEnded OnRescueDragEnded;

	UPROPERTY(BlueprintAssignable)
	FLyraHealth_RescueDragMovingChanged OnRescueDragMovingChanged;

	UPROPERTY(BlueprintReadWrite, Transient)
	float GiveUpDownedEnergy = 0.0f;

	UPROPERTY(BlueprintReadWrite, Transient)
	float GiveUpDownedEnergyMax = 100.0f;

	UPROPERTY(Transient)
	float GiveUpDownedConsumeRate = 30.0f;

	UPROPERTY(Transient)
	float GiveUpDownedRecoveryRate = 40.0f;

	UPROPERTY(Transient)
	bool bGiveUpDownedConsuming = false;

	UPROPERTY(Transient)
	float LastRescueRequestTime = -1000000.0f;

	UFUNCTION(BlueprintCallable, Category="Lyra|Downed")
	void InitializeGiveUpDownedEnergyFromSettings();

	UFUNCTION(BlueprintCallable, Category="Lyra|Downed")
	void StartGiveUpDownedConsume();

	UFUNCTION(BlueprintCallable, Category="Lyra|Downed")
	void StopGiveUpDownedConsume();

	UFUNCTION(BlueprintCallable, Category="Lyra|Downed")
	void NotifyGiveUpDownedSucceededLocal();

	UFUNCTION(BlueprintCallable, Category="Lyra|Downed")
	int32 GetRemainingDownCount();
	
	UFUNCTION(Server, Reliable)
	void ServerRequestGiveUpDownedDeath();

	UFUNCTION(Server, Unreliable)
	void ServerBroadcastRescueRequest();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastRescueRequested();

	UFUNCTION()
	void LocalRescueRequested();

	UFUNCTION()
	void ServerFinishRescue();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastBeginRescueDrag(AActor* RescuerActor);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastEndRescueDrag();

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastRescueDragMoving(AActor* RescuerActor, bool bMoving);

	UFUNCTION(Server, Reliable)
	void ServerStartRescue();

	UFUNCTION(Server, Reliable)
	void ServerStopRescue();

	UFUNCTION(BlueprintCallable, Category="Lyra|Downed")
	ULyraHealthComponent* GetLocalRescueTarget() const { return LocalRescueTarget.Get(); }

	UFUNCTION(BlueprintCallable, Category="Lyra|Downed")
	bool GetIsBeingRescue() const { return bRescueInProgress; }

	UFUNCTION(Server, Reliable)
	void ServerRequestStartRescue(AActor* TargetActor);

	UFUNCTION(Server, Reliable)
	void ServerRequestStopRescue(AActor* TargetActor);

	UFUNCTION(Server, Reliable)
	void ServerRequestSetRescueDragMoving(AActor* TargetActor, bool bMoving);

protected:
	UFUNCTION()
	void OnRep_IsDowned(bool bOldIsDowned);

	UFUNCTION()
	void OnServerNetCleanup(AActor* PlayerControllerActor);

	void HandleDownedHealthChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);
	void HandleOutOfDownedHealth(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);
	void EnterDownedState(AActor* DamageInstigator, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude);
	void ExitDownedState();
	void TickDownedDecay(float DeltaTime);
	void TickRescueProgress(float DeltaTime);

	UPROPERTY(Replicated)
	int32 RemainingDownCount = 0;

	UPROPERTY(ReplicatedUsing=OnRep_IsDowned)
	bool bIsDowned = false;

	UPROPERTY(Replicated)
	float RescuePercent = 0.0f;

	UPROPERTY()
	bool bPauseDownedDecay = false;

	UPROPERTY(Replicated)
	bool bRescueInProgress = false;

private:
	UPROPERTY(Transient)
	TWeakObjectPtr<ULyraHealthComponent> LocalRescueTarget;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> RescueDragRescuerActor;

	void UpdateLocalRescueTarget();
#pragma endregion
};
