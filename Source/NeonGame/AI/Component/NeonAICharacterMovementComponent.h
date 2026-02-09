// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "ActorPooling/NeonActorPoolInterface.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "AI/NeonAICommon.h"
#include "AI/NeonAIConfigAsset.h"
#include "NeonAICharacterMovementComponent.generated.h"

class ANeonAICharacter;
/**
 * FAIMovementPattern
 *
 *	AI Movement pattern for different move style
 */
USTRUCT(BlueprintType)
struct FAIMovementPattern
{
	GENERATED_BODY()

	FAIMovementPattern()
	{
		MaxWalkSpeed = 500.f;
		YawRotateRate = 3.f;
	}

	// 对应的移动模式预设名称，设置步态、动画姿态后自动填充
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MovementPattern", meta = (AllowPrivateAccess = "true", ToolTip = "Select a movement pattern preset to fill in the rotation, gait, and animation posture."))
	FName MovementPatternPresetName;

	// 对应的动画姿态，为空不改变动画姿态
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MovementPattern", DisplayName = "StanceTag", meta = (Categories = "Monster.Stance"),DisplayName = "StanceTag")
	FGameplayTag PostureTag = FGameplayTag::RequestGameplayTag(TEXT("Monster.Stance.Rlx01"), false);

	// 对应的动画步态
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MovementPattern", meta = (Categories = "Monster.Gait"))
	FGameplayTag GaitTag = FGameplayTag::RequestGameplayTag(TEXT("Monster.Gait.Walk"), false);

	// 当前行为模式下最大移动速度(cm/s)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MovementPattern", meta = (ClampMin = 0, UIMin = 0))
	float MaxWalkSpeed = 500.0f;

	// 当前行为模式下最大旋转速度(°/s)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MovementPattern", meta = (ClampMin = 0, UIMin = 0))
	float YawRotateRate = 3.f;

	// 输入方向改变频率限制，>0时超过改时间才能改变输入方向(s)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MovementPattern", meta = (ClampMin = 0, UIMin = 0))
	float InputDirectionChangeFrequencyLimit = 0.5f;
};

/**
 * UNeonAIMovementConfigAsset
 *
 *	The character movement component config for ai
 */
UCLASS(Const)
class UNeonAIMovementConfigAsset : public UNeonAIPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UNeonAIMovementConfigAsset();
	virtual void ApplyConfig(AActor* InActor) override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MovementPattern", meta = (GetOptions = "/Script/NeonGame.NeonAIAnimSettings.GetAllStanceGaitCombinations"))
	FName DefaultMovementPatternPresetName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MovementPattern", meta=(TitleProperty="MovementPatternPresetName"))
	TArray<FAIMovementPattern> MovementPatternList;

	// UFUNCTION()
	// static TArray<FString> GetContextualMovementPatternNames();
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonAICMC_MovementPatternChanged, FAIMovementPattern, OldMovementPattern, FAIMovementPattern, NewMovementPattern);

/**
 * UNeonAICharacterMovementComponent
 *
 *	The character movement component class for ai
 */
UCLASS(Config = Game)
class NEONGAME_API UNeonAICharacterMovementComponent : public UNeonCharacterMovementComponentBase, public INeonObjectPoolInterface
{
	GENERATED_BODY()

public:

	UNeonAICharacterMovementComponent(const FObjectInitializer& ObjectInitializer);


protected:
	//~ Begin UObject Interface
	virtual void PostLoad() override;
	//~ End UObject Interface

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
	virtual void InitializeComponent() override;
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float GetGravityZ() const override;
	virtual void StopMovementImmediately() override;
	//~ Begin INeonObjectPoolInterface
	virtual void PrepareForGame(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
	virtual void PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
	//~ End INeonObjectPoolInterface

public:
	void SetMovementConfigAsset(UNeonAIMovementConfigAsset* InMovementConfigAsset);

	virtual void RequestRootMotionMove(const FVector& MoveDirection) override;
	
	virtual void ResponseInputDirection(const EInputDirection InInputDirection, const FRotator InInputRotation) override;

	// 获取刹车距离
	virtual float GetAcceptableRadius(bool bMaxDist) const override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", meta=(ShowInnerProperties))
	TObjectPtr<UNeonAIMovementConfigAsset> MovementConfigAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	float		RotateDirectionAnlgeSpeed = 5.f;


	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ANeonAICharacter> AIOwner;

	FVector CachedMoveDirection;

	float LastRotateYaw;


#pragma region [Movement Pattern]
	
public:
	//UE_DEPRECATED(5.6, "use movement pattern preset instead.")
	// UFUNCTION(BlueprintCallable, Category = "MovementPattern")
	// FGameplayTag GetMovementPatternTag() const { return CurrentMovementPattern; }

	//UE_DEPRECATED(5.6, "use movement pattern preset instead.")
	void UpdateMovementPattern(FGameplayTag NewMovementPattern);

	virtual void PhysicsLocallyRotation(float DeltaTime, float InIncrementalAngle = -1.f);

	virtual void CalculateDesiredRotation(FRotator& OutRotation);

	virtual void PhysicsDesiredRotation(const float InDeltaSeconds, const FRotator& InDesiredRotation, const float* InIncrementalAngle = nullptr, FQuat* OutRotation = nullptr);

#if 1
	UFUNCTION(BlueprintCallable, Category = "MovementPattern", meta = (DisplayName = "Update Movement Pattern Tag"))
	void K2_UpdateMovementPatternTag(UPARAM(meta = (Categories = "AI.Behavior")) FGameplayTag NewMovementPattern)
	{
		UpdateMovementPattern(NewMovementPattern);
	}
#endif

	UFUNCTION(BlueprintCallable, Category = "MovementPattern")
	void UpdateMovementPattern(const FName NewMovementPattern);

	UFUNCTION(BlueprintCallable, Category = "MovementPattern")
	FName GetMovementPatternPresetName() const { return CurrentMovementPatternPresetName; }
	UFUNCTION(BlueprintCallable, Category = "MovementPattern")
	
	void UpdateMovementPatternPreset(FName NewMovementPatternPresetName);

	UFUNCTION(BlueprintCallable, Category = "MovementPattern")
	bool IsMovementPatternPresetValid(FName MovementPatternPresetName) const;

	UPROPERTY(BlueprintAssignable, DisplayName="OnMovementPatternChanged")
	FNeonAICMC_MovementPatternChanged K2_OnMovementPatternChanged;
	
	void InitializeMovementPattern();

	UFUNCTION(BlueprintPure, Category = "MotionWarping")
	FVector GetJumpTargetLocation() const;


	UFUNCTION(BlueprintCallable, Category = "MotionWarping")
	void SetJumpTargetLocation(const FVector LastJumpTargetLocation);

	UFUNCTION(BlueprintCallable, Category = "MotionWarping")
	void ClearJumpTargetLocation();

#pragma region MoveStair
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoveStair")
	bool	bEnableMoveOnStairMovement = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoveStair")
	float	MoveStairSpeed = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoveUpStair")
	float	MoveUpStairTraceDist = 150.f;
	//允许进行爬升的最小高度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoveUpStair")
	float	StepUpMinHeightDiff = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoveDownStair")
	float	MoveDownStairTraceDist = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoveDownStair")
	float	StepDownMinHeightDiff = 10.f;

protected:
	
	virtual void MoveAlongFloor(const FVector& InVelocity, float DeltaSeconds, FStepDownResult* OutStepDownResult = NULL);

	virtual void AdjustFloorHeight();

	bool bEnableAdjustFloorHeight;

#pragma endregion

	void TickPendingMovementPattern();

	void SetPendingMovementPattern(FName NewMovementPatternPresetName);

	void ClearPendingMovementPattern();

	FORCEINLINE FName GetPendingMovementPattern() const { return PendingMovementPatternPresetName; }
	
	void UpdateMovementPatternPreset_Internal(FName NewMovementPatternPresetName);
	
	virtual void OnMovementPatternChanged(const FAIMovementPattern& OldMovementPatternConfig, const FAIMovementPattern& NewMovementPatternConfig);

	// Deprecated
	UFUNCTION()
	void OnRep_CurrentMovementPattern(FGameplayTag LastMovementPattern);

	UFUNCTION()
	void OnRep_MovementPatternPresetName(FName LastMovementPatternPresetName);

	UFUNCTION()
	void OnRep_JumpTargetLocation(FVector LastJumpTargetLocation);



protected:
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MovementPattern", meta=(TitleProperty="MovementPatternPresetName", EditCondition="MovementConfigAsset == nullptr", EditConditionHides))
	TArray<FAIMovementPattern> MovementPatternList;

	//UE_DEPRECATED(5.6, "use movement pattern preset instead.")
	// UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MovementPattern", meta=(EditCondition="!bUseVirtualRootMotion", EditConditionHides, GetOptions = "/Script/NeonGame.NeonAIAnimSettings.GetAllStanceGaitCombinations"))
	// FGameplayTag DefaultMovementPattern = FGameplayTag::RequestGameplayTag(TEXT("AI.Behavior.Patrol"));
	//
	//UE_DEPRECATED(5.6, "use movement pattern preset instead.")
	UPROPERTY(BlueprintReadWrite, Category = "MovementPattern", ReplicatedUsing=OnRep_CurrentMovementPattern)
	FGameplayTag CurrentMovementPattern;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MovementPattern", meta = (GetOptions = "/Script/NeonGame.NeonAIAnimSettings.GetAllStanceGaitCombinations"))
	FName DefaultMovementPatternPresetName;

	// 下一帧将要设置的移动模式预设名称
	UPROPERTY(Transient)
	FName PendingMovementPatternPresetName;

	// 存在待处理的复制移动模式预设
	uint8 bHasPendingReplicatedMovementPattern : 1 = false;

	UPROPERTY(BlueprintReadWrite, Category = "MovementPattern", ReplicatedUsing=OnRep_MovementPatternPresetName)
	FName CurrentMovementPatternPresetName;

	//给技能跳跃的目标点使用
	UPROPERTY(BlueprintReadWrite, Category = "MotionWarping", ReplicatedUsing = OnRep_JumpTargetLocation)
	FVector JumpTargetLocation;

	float InputDirectionChangeFrequencyLimit = 0.f;

private:
	TMap<FName, FAIMovementPattern> CachedMovementPattern;

	double LastUpdateInputDirectionTime = -1.f;

	EInputDirection LastMoveInputDirection = EInputDirection::MAX;

	uint8 bDisabledControllerRotationUpdateWhenPendingMovementPattern : 1 = false;

	uint8 bEnableMovementPatternTransitionCheck : 1 = true;

#pragma endregion [Movement Pattern]
};
