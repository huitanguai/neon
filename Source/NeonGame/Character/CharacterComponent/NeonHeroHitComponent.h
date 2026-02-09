// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "PhysicsControlLimbData.h"
#include "GameplayAbilities/Public/Abilities/GameplayAbilityTypes.h"
#include "Components/PawnComponent.h"
#include "Engine/DataAsset.h"
#include "Character/CharacterCompHookInterface.h"
#include "NeonHeroHitComponent.generated.h"

class UAkCallbackInfo;
enum class EAkCallbackType : uint8;
class UAkSwitchValue;
class UAkAudioEvent;
struct FRepDamageInfo;
struct FNeonHitOutputFilter;
struct FNeonHitFilter;
class UChooserTable;
enum class EHeroHitDirection : uint8;
struct FNeonDamageResult;
struct FNeonDamageContext;
class ALyraCharacter;
struct FGameplayEffectSpec;
class ULyraHealthSet;
class UAnimMontage;
class UNiagaraSystem;

USTRUCT(BlueprintType)
struct FNeonImpactSoundFilter
{
	GENERATED_USTRUCT_BODY()
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	FGameplayTagContainer DamageTag = FGameplayTagContainer::EmptyContainer;
	
	FNeonImpactSoundFilter()
	{
	}
};

USTRUCT(BlueprintType)
struct FNeonImpactSoundOutputFilter
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	TObjectPtr<UAkSwitchValue> OutputSwitch;
	
	FNeonImpactSoundOutputFilter()
	{
	}
};

USTRUCT(BlueprintType)
struct FNeonHitVfxFilter
{
	GENERATED_USTRUCT_BODY()
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = Settings)
	FGameplayTagContainer DamageTag = FGameplayTagContainer::EmptyContainer;
	
	FNeonHitVfxFilter()
	{
	}
};

USTRUCT(BlueprintType)
struct FNeonHitVfxOutputFilter
{
	GENERATED_USTRUCT_BODY()
	
	FNeonHitVfxOutputFilter()
	{
	}
};

USTRUCT()
struct FNeonGameplayAbilityTargetData_HitReaction : public FGameplayAbilityTargetData
{
	GENERATED_BODY()

	UPROPERTY()
	EHeroHitDirection HitDirection;

	UPROPERTY()
	FVector HitWorldDirection;

	UPROPERTY()
	float Damage;

	UPROPERTY()
	FGameplayTagContainer DamageTags;

	static FGameplayAbilityTargetDataHandle MakeTargetDataHandle(EHeroHitDirection InHitDirection, float InDamage, FGameplayTagContainer InDamageTags , FVector InHitWorldDirection);

	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_HitReaction::StaticStruct();
	}
};

template <>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_HitReaction> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_HitReaction>
{
	enum
	{
		WithNetSerializer = true
	};
};

USTRUCT(BlueprintType)
struct FNeonGameplayAbilityTargetData_Ragdoll : public FGameplayAbilityTargetData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Ragdoll")
	FVector HitDirection;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Ragdoll")
	float HitImpulseStrength;

	static FGameplayAbilityTargetDataHandle MakeTargetDataHandle(FVector InHitDirection, float InHitImpulseStrength);

	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FNeonGameplayAbilityTargetData_Ragdoll::StaticStruct();
	}
};

template <>
struct TStructOpsTypeTraits<FNeonGameplayAbilityTargetData_Ragdoll> : public TStructOpsTypeTraitsBase2<FNeonGameplayAbilityTargetData_Ragdoll>
{
	enum
	{
		WithNetSerializer = true
	};
};

UCLASS()
class NEONGAME_API UNeonHitDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Ragdoll")
	float RagdollThreshold = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ragdoll")
	float RagdollCooldownTime = 2.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ragdoll")
	float RagdollScale = 50.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ragdoll")
	float RagdollStopSpeed = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "Ragdoll")
	float RagdollGetupPercentage = .8f;

	// 最大Ragdoll强度
	UPROPERTY(EditDefaultsOnly, Category = "Ragdoll")
	float MaxRagdollStrength = 15000.f;

	// Ragdoll上抬角度，仅影响受击调用的，不影响主动调用的
	UPROPERTY(EditDefaultsOnly, Category = "Ragdoll")
	float RagdollVerticalAngleDegrees = 45.f;

	// 是否绘制出Ragdoll方向，只在受击时，且不是shipping版本起作用
	UPROPERTY(EditDefaultsOnly, Category = "Ragdoll")
	bool bDrawRagdollDirection = true;

	// 最短Ragdoll时间，如果进入了Ragdoll，至少会持续这么长时间
	UPROPERTY(EditDefaultsOnly, Category = "Ragdoll")
	float InitialDelay = 0.5f;

	// 最大Ragdoll时间，如果进入了Ragdoll，超过了这个时间一定会退出
	UPROPERTY(EditDefaultsOnly, Category = "Ragdoll")
	float MaxRagdollDuration = 5.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Chooser")
	TSoftObjectPtr<UChooserTable> AnimationChooser;

	// 重受击声音
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitReactionSound")
	TSoftObjectPtr<UAkAudioEvent> HeavyHitSound;

	// 轻受击声音
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitReactionSound")
	TSoftObjectPtr<UAkAudioEvent> LightHitSound;

	// 区分轻受击和重受击的阈值，这里用于播角色的叫喊声
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitReactionSound")
	float HitThreshold = 50.f;

	// 受击CD(角色叫声)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitReactionSound")
	float HitReactionSoundCooldown = 5.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Chooser")
	TSoftObjectPtr<UChooserTable> ImpactSoundChooser;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Chooser")
	TSoftObjectPtr<UChooserTable> HitVfxChooser;
	
	UPROPERTY(EditDefaultsOnly, Category = "HitDisplacement")
	TSoftObjectPtr<UCurveFloat> DamageToDisplacementCurve;

	UPROPERTY(EditDefaultsOnly, Category = "HitDisplacement")
	TSoftObjectPtr<UCurveFloat> DamageToDisplacementDurationCurve;

	UPROPERTY(EditDefaultsOnly, Category = "HitDisplacement")
	FGameplayTagContainer DisplacementTriggerTags;
	
	// 是否启用受击未命中攻击
	UPROPERTY(EditDefaultsOnly, Category = "HitMissed")
	bool bEnableHitMissed = true;
	// 角色的受击未命中Box大小
	UPROPERTY(EditDefaultsOnly, Category = "HitMissed")
	FVector HitMissedBoxExtent = FVector(150.f, 150.f, 225.f);
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonHeroHitComponent : public UActorComponent, public ICharacterCompHookInterface
{
	GENERATED_BODY()

public:
	UNeonHeroHitComponent(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void OnCharacterDeathStart() override;
	virtual void OnCharacterDeathFinished() override;
	virtual void OnCharacterRespawn() override;

	UFUNCTION(BlueprintCallable, Category = "Ragdoll")
	void StartRagdoll(FVector HitDirection, float HitImpulseStrength);

	UFUNCTION(BlueprintCallable, Category = "Ragdoll")
	void StopRagdoll();

	UFUNCTION(Server, Reliable)
	void ServerStartRagdoll(FVector HitDirection, float HitImpulseStrength);

	UFUNCTION(Server, Reliable)
	void ServerStopRagdoll();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastStartRagdoll(FVector HitDirection, float HitImpulseStrength);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastStopRagdoll();

	bool IsRagdollingAllowedToStart() const;

	UFUNCTION(BlueprintCallable, Category = "Hit")
	EHeroHitDirection CalculateHitDirection(const FVector& HitLocation);

	UFUNCTION(BlueprintCallable, Category = "Ragdoll")
	FORCEINLINE bool GetIsRagdoll() const
	{
		return bIsRagdoll;
	}

	FVector RagdollVelocity;
	
	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<UNeonHitDataAsset> HitConfig;
	
	UNeonHitDataAsset* GetHitConfig();

	float CurrentCooldownEndTime;
	
	UAnimMontage* SelectGetUpMontage() const;
protected:
	
	FGameplayTag LightHitReactTriggerTag;

	FGameplayTag HeavyHitReactTriggerTag;
	
	FGameplayTag RagdollTriggerTag;

	UPROPERTY()
	TObjectPtr<ALyraCharacter> OwnerCharacter;

	UPROPERTY(Replicated)
	bool bIsRagdoll;

	UPROPERTY(Replicated)
	bool bFaceUp;

    UPROPERTY()
    FVector RagdollTargetLocation;

	float CurrentRagdollCooldownEndTime;
	
	bool bGrounded;

	bool bIsPlayingImpactSound = false;

	float CurrentHitReactionSoundCooldownEndTime = 0.f;

	float RagdollStartTime = 0.f;
	
	UFUNCTION()
	void OnDamageReceived(const FRepDamageInfo& DamageInfo);

	void BindDamageEventReceived();
	void UnbindDamageEventReceived();

	void EndHitRelatedAbilities();
	bool IsRagdollAbilityActive() const;
	
	void RefreshRagdoll(float DeltaTime);
	FVector RagdollTraceGround(bool& bInGrounded) const;

    UFUNCTION(Server, Unreliable)
    void ServerSetRagdollTargetLocation(const FVector_NetQuantize& NewTargetLocation);

    UFUNCTION(NetMulticast, Unreliable)
    void MulticastSetRagdollTargetLocation(const FVector_NetQuantize& NewTargetLocation);

	void SetRagdollTargetLocation(const FVector& NewTargetLocation);

	bool IsRagdollingAllowedToStop() const;
	
    UFUNCTION()
    void OnImpactSoundCallback(EAkCallbackType CallbackType, UAkCallbackInfo* CallbackInfo);

	void PostImpactSound(const FRepDamageInfo& DamageInfo);

	void PostHitReactionSound(const FRepDamageInfo& DamageInfo);

	void PostHitVfx(const FRepDamageInfo& DamageInfo);
	
};
