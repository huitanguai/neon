#pragma once
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NeonGameplayAbility_ObstacleCrossing.generated.h"

class UObject;
struct FFrame;
struct FGameplayAbilityActorInfo;
struct FGameplayTagContainer;
class UCurveFloat;
struct FNeonGameplayAbilityTargetData_ObstacleCrossingFullInfo;
class ALyraCharacter;

USTRUCT(BlueprintType)
struct FObstacleCrossingAnimation
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "ObstacleCrossing")
	float StartHeight = 30.f;

	UPROPERTY(EditAnywhere, Category = "ObstacleCrossing")
	float EndHeight = 50.f;

	UPROPERTY(EditAnywhere, Category = "ObstacleCrossing")
	TObjectPtr<UAnimMontage> AnimMontage;

	UPROPERTY(EditAnywhere, Category = "ObstacleCrossing")
	TObjectPtr<UAnimMontage> IdleLeftAnimMontage;

	UPROPERTY(EditAnywhere, Category = "ObstacleCrossing")
	TObjectPtr<UAnimMontage> IdleRightAnimMontage;

	UPROPERTY(EditAnywhere, Category = "ObstacleCrossing")
	TObjectPtr<UAnimMontage> RunLeftAnimMontage;

	UPROPERTY(EditAnywhere, Category = "ObstacleCrossing")
	TObjectPtr<UAnimMontage> RunRightAnimMontage;

	UPROPERTY(EditAnywhere, Category = "ObstacleCrossing")
	TObjectPtr<UAnimMontage> SprintLeftAnimMontage;

	UPROPERTY(EditAnywhere, Category = "ObstacleCrossing")
	TObjectPtr<UAnimMontage> SprintRightAnimMontage;
};

/**
 * UNeonGameplayAbility_ObstacleCrossing
 *
 *	Gameplay ability used for character ObstacleCrossing.
 */
UCLASS()
class UNeonGameplayAbility_ObstacleCrossing : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UNeonGameplayAbility_ObstacleCrossing(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
protected:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual bool ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* Payload) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual bool OnTick(float DeltaTime) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	UFUNCTION()
	void OnMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnMovementModeChanged(ACharacter* Character, EMovementMode PrevMovementMode, uint8 PreviousCustomMode);
	void ObstacleCrossingEndAbility();
public:
	bool CheckObstacleCrossing(ALyraCharacter* LyraCharacter, FNeonGameplayAbilityTargetData_ObstacleCrossingFullInfo& ObstacleCrossingFullInfo);
public:
	UPROPERTY(EditAnywhere, Category = "ObstacleCrossing|ClimbAnimation")
	TArray<FObstacleCrossingAnimation> ObstacleCrossingAnimations;

	UPROPERTY(EditAnywhere, Category = "ObstacleCrossing|ClimbAnimation")

	float HideActiveWeaponOverHeight = 150.f;

	UPROPERTY(Transient)
	TObjectPtr<UObject> TaskObject1;

	UPROPERTY(Transient)
	TObjectPtr<UPrimitiveComponent> ObstacleComponent;

	bool bActorWeapon = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float AttachOffset = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float SprintCheckDistance = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float RunCheckDistance = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float IdleCheckDistance = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float IdleMaxVaultDepth = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float RunMaxVaultDepth = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float SprintMaxVaultDepth = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float ActorStandRadius = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float MaxClimbHeight = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float MinClimbHeight = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float MaxLandGroundHeight = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float AllowToWarpLandHeight = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	float AdjustClimbHeightZ = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Across")
	float MinAcrossHeight = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Across")
	float MaxAcrossHeight = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Across")
	float AcrossCheckDistance = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Across")
	float AcrossRunCheckDistance = 135.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Across")
	float AcrossCheckDepth = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Vault/Climb")
	bool bIgnoreComponentWhenObstacleCrossing = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Common")
	float ParkourCameraMaxOffsetY;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Common")
	float TraceObstacleNormalOffset = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Common")
	float TraceVerticalOffset = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Common")
	float TraceObstacleHeightSphereRadius = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Common")
	float TraceHorizontalOffset = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Common")
	float CapsuleToFloorZOffset = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Common")
	int AcrossTickFrame = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Common")
	float Actor2ObstracleLimitYawAngle = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Common")
	float HorizontalLimitPitchAngle = 75.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Common")
	float HorizontalLimitPitchHeight = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Common")
	float VerticalLimitPitchAngle = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ObstacleCrossing|Debug")
	bool bShowLogInfo = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	bool bObstacleCrossingDebug = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	int FootIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	TEnumAsByte<EDrawDebugTrace::Type> DrawDebugTrace = EDrawDebugTrace::Type::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	float Step1DebugTime = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	float Step2DebugTime = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	float Step3DebugTime = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	float Step4DebugTime = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	float Step5DebugTime = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	float Step6DebugTime = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	float Step7DebugTime = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	float Step8DebugTime = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	float Step9DebugTime = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ObstacleCrossing|Debug")
	float Step10DebugTime = 0.f;
};
