// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/PawnComponent.h"
#include "Engine/DataAsset.h"
#include "NeonMovementFXComponent.generated.h"


class ACharacter;
class UCameraShakeBase;
class UAkAudioEvent;
class ULyraCharacterMovementComponent;
class ALyraCharacter;
class ULyraHealthComponent;
class UChooserTable;

UCLASS()
class NEONGAME_API UNeonMovementFXDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Camera Shake")
	TSubclassOf<UCameraShakeBase> LightLandingCameraShake;

	UPROPERTY(EditDefaultsOnly, Category = "Camera Shake")
	TSubclassOf<UCameraShakeBase> LightLandingGunFireCameraShake;

	UPROPERTY(EditDefaultsOnly, Category = "Camera Shake")
	TSubclassOf<UCameraShakeBase> MediumLandingCameraShake;

	UPROPERTY(EditDefaultsOnly, Category = "Camera Shake")
	TSubclassOf<UCameraShakeBase> MediumLandingGunFireCameraShake;

	UPROPERTY(EditDefaultsOnly, Category = "Camera Shake")
	TSubclassOf<UCameraShakeBase> HeavyLandingCameraShake;

	UPROPERTY(EditDefaultsOnly, Category = "Camera Shake")
	TSubclassOf<UCameraShakeBase> HeavyLandingGunFireCameraShake;

	UPROPERTY(EditDefaultsOnly, Category = "Camera Shake")
	TSubclassOf<UCameraShakeBase> DiveLandingCameraShake;

	// 左脚Camera Shake
	UPROPERTY(EditDefaultsOnly, Category = "Footstep")
	TSubclassOf<UCameraShakeBase> LeftFootstepCameraShake;

	UPROPERTY(EditDefaultsOnly, Category = "Footstep")
	float LeftFootScale = 1.f;
	
	// 右脚Camera Shake
	UPROPERTY(EditDefaultsOnly, Category = "Footstep")
	TSubclassOf<UCameraShakeBase> RightFootstepCameraShake;

	UPROPERTY(EditDefaultsOnly, Category = "Footstep")
	float RightFootScale = 1.f;
};

UENUM(BlueprintType)
enum class ENeonDownedVoiceType : uint8
{
	Downed = 0,
	DyingLoop = 1,
	Recover = 2
};

USTRUCT(BlueprintType)
struct FNeonHeroIdAudioChooserFilter
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	int32 HeroId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings)
	ENeonDownedVoiceType VoiceType;

	FNeonHeroIdAudioChooserFilter(): VoiceType()
	{
	}
};

USTRUCT(BlueprintType)
struct FNeonHeroIdAudioChooserOutputFilter
{
	GENERATED_USTRUCT_BODY()

	FNeonHeroIdAudioChooserOutputFilter() {}
};

UCLASS()
class NEONGAME_API UNeonDownedAudioDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Downed|Self")
	TSoftObjectPtr<UAkAudioEvent> DyingImpactEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Downed|Self")
	TSoftObjectPtr<UAkAudioEvent> DyingHeartbeatLoopEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Downed|Self")
	TSoftObjectPtr<UAkAudioEvent> DyingFilterLoopEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Downed|Self")
	TSoftObjectPtr<UAkAudioEvent> DyingRecoverEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Downed|Rescue")
	TSoftObjectPtr<UAkAudioEvent> HealerStartEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Downed|Rescue")
	TSoftObjectPtr<UAkAudioEvent> HealerStopEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Downed|Rescue")
	TSoftObjectPtr<UAkAudioEvent> DyingDragLoopEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Downed|Voice")
	TSoftObjectPtr<UChooserTable> VoiceChooser;
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonMovementFXComponent : public UPawnComponent
{
	GENERATED_BODY()

public:
	UNeonMovementFXComponent(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, Category = "Sound")
	TObjectPtr<UNeonMovementFXDataAsset> MovementDA;

	UPROPERTY(EditAnywhere, Category = "Sound")
	TObjectPtr<UNeonDownedAudioDataAsset> DownedAudioDA;

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnFootstep(UAkAudioEvent* AudioEvent);
	void PlayFootstepSound(UAkAudioEvent* AudioEvent = nullptr) const;
	void HandleFootstepCameraShake() const;

	TWeakObjectPtr<ALyraCharacter> CharacterPtr;
	TWeakObjectPtr<ULyraHealthComponent> HealthCompPtr;
	TWeakObjectPtr<AActor> LastRescuerActorPtr;

	bool bSuppressRecoverCues = false;

	int32 DownedHeartbeatPlayingId = 0;
	int32 DownedFilterPlayingId = 0;
	int32 DownedDyingVoicePlayingId = 0;
	int32 DownedDragPlayingId = 0;
	int32 HealerStartPlayingId = 0;

	int32 PostEventSoft(const TSoftObjectPtr<UAkAudioEvent>& AudioEvent, AActor* TargetActor) const;
	int32 PostEventRaw(UAkAudioEvent* AudioEvent, AActor* TargetActor) const;
	void StopPlayingId(int32& PlayingId) const;
	UAkAudioEvent* EvaluateVoiceFromChooser(const UChooserTable* ChooserTable, ENeonDownedVoiceType VoiceType) const;

	UFUNCTION()
	void OnCharacterJumped();

	UFUNCTION()
	void OnCharacterLanded(const FHitResult& Hit);
	void PlayLandingCameraShake() const;

	UFUNCTION()
	void OnCharacterDiveLanded();

	UFUNCTION()
	void OnCharacterDeath(ACharacter* DeadCharacter);

	UFUNCTION()
	void OnDownedStarted(ULyraHealthComponent* HealthComponent);

	UFUNCTION()
	void OnDownedEnded(ULyraHealthComponent* HealthComponent);

	UFUNCTION()
	void OnRescueDragStarted(AActor* RescuerActor);

	UFUNCTION()
	void OnRescueDragEnded(AActor* RescuerActor);

	UFUNCTION()
	void OnRescueDragMovingChanged(AActor* RescuerActor, bool bMoving);
};
