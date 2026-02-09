
#pragma once

#include "CoreMinimal.h"
#include "VMM_Types.h"
#include "GameplayTagContainer.h"
#include "Abilities/GameplayAbility.h"
#include "Animation/AnimInstance.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "VMM_GameplayAbility_Locomotion.generated.h"

class UAnimInstance;
class UMovementComponent;
class UCharacterMovementComponent;
class ANeonCharacterBase;
class UNeonCharacterMovementComponentBase;

/**
 * 
 */
UCLASS()
class NEONGAME_API UVMM_GameplayAbility_Locomotion : public ULyraGameplayAbility
{
	GENERATED_BODY()
	
public:

	UVMM_GameplayAbility_Locomotion(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Actually activate ability, do not call this directly */
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle InHandle
		, const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo
		, const FGameplayEventData* InTriggerEventData) override;

	/** Native function, called if an ability ends normally or abnormally. If bReplicate is set to true, try to replicate the ending to the client/server */
	virtual void EndAbility(const FGameplayAbilitySpecHandle InHandle
		, const FGameplayAbilityActorInfo* InActorInfo, const FGameplayAbilityActivationInfo InActivationInfo
		, bool bReplicateEndAbility, bool bWasCancelled) override;
	
	/** Convenience method for abilities to get animation instance - useful for aiming abilities */
	UFUNCTION(BlueprintCallable, DisplayName = "GetAnimInstanceFromActorInfo", Category = Ability)
	UAnimInstance* GetAnimInstanceFromActorInfo() const;

	/** Convenience method for abilities to get movement component - useful for aiming abilities */
	UFUNCTION(BlueprintCallable, DisplayName = "GetMovementComponentFromActorInfo", Category = Ability)
	UMovementComponent* GetMovementComponentFromActorInfo() const;

	/** Convenience method for abilities to get character movement component - useful for aiming abilities */
	UFUNCTION(BlueprintCallable, DisplayName = "GetCharacterMovementComponentFromActorInfo", Category = Ability)
	UCharacterMovementComponent* GetCharacterMovementComponentFromActorInfo() const;
	
	/** Convenience method for abilities to get character movement component - useful for aiming abilities */
	UFUNCTION(BlueprintCallable, DisplayName = "GetVirtualCharacterMovementComponentFromActorInfo", Category = Ability)
	UNeonCharacterMovementComponentBase* GetVirtualCharacterMovementComponentFromActorInfo() const;

	/** Response movement direction changed callback from movement component - LocallyControlled */
	UFUNCTION()
	virtual void ResponseMovementDirection(UNeonCharacterMovementComponentBase* InMovementComp);


#pragma region Chooser

public:
	virtual FChooserFilterParameters GetChooserFilterParameters(ELocomotionStatus InLocomotionStatus, FChooserFootPositionSelection InFootPositionSelection);

	FChooserFilterParameters GetCurrentChooserFilterParameter() const;

protected:
	
	FChooserFilterParameters CurrentChooserFileterParam;

#pragma endregion

	
#pragma region Virtual Animation Skills

protected:

	UPROPERTY()
	TObjectPtr<const class UVMM_LocomotionData> ActivateDataAsset;

	/** Data structure for montages that were instigated locally (everything if server, predictive if client. replicated if simulated proxy) */
	FVirtualSkillParamsGroup SkillParamsGroup;

	/** Plays a skill montage and handles replication and prediction based on passed in ability/activation info */
	virtual int32 PlaySkillMontage(ELocomotionStatus Status, const FVirtualSkillParamsGroup& InSkillParamsGroup, UAnimMontage*& OutPlayMontage, float InPlayRate = 1.f, float InStartPosition = 0.f, const UVMM_LocomotionData* FutureData = nullptr);

	/** Stop a skill montage and handles replication and prediction based on passed in ability/activation info */
	virtual bool StopSkillMontage(int32 LocalID);

protected:

	bool bIsBlendingOut = false;

	/** Cached montage blend out delegate */
	FOnMontageBlendingOutStarted MontageBlendOutDelegate;

	/** Cached montage blend ended delegate */
	FOnMontageEnded MontageBlendEndedDelegate;

	/** Clear last animation skill montage runtime data and bind event */
	virtual void OnClearAnimSkillRuntimeData(UAnimMontage* InMontage);

	/** Play Skill: Montage blend out event */
	UFUNCTION()
	virtual void OnAnimSkillMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted, ELocomotionStatus InStaus);

	/** Play Skill: Montage blend ended event */
	UFUNCTION()
	virtual void OnAnimSkillMontageBlendEndedEvent(UAnimMontage* InMontage, bool bInterrupted);

	float GetRotationAlphaCuvre(UAnimMontage* Montage) const;

	bool bSendFutureData = false;

#pragma endregion


#pragma region Config

protected:

	/** Movement mode tags */
	UPROPERTY(EditDefaultsOnly, Category = Config)
	TMap<TEnumAsByte<EMovementMode>, FGameplayTag> MovementModeTags;

	/** Jump apex state tag */
	UPROPERTY(EditDefaultsOnly, Category = Config)
	FGameplayTag JumpApexTag;

	/** Stop animation early blend out tag */
	UPROPERTY(EditDefaultsOnly, Category = Config)
	FGameplayTagContainer EarlyStopBlendOutTags;

#pragma endregion


	/** Listen game play tag event handle */
	TMap<FGameplayTag, FDelegateHandle> RegisteredGameplayTagsEventHandles;

	// Rotation Mode Changed Event
	UFUNCTION()
	virtual void OnRotationModeChangedEventCallback(const FGameplayTag InTag, int32 InTagCount);

	void RegisterRotationModeChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC);

	void UnRegisterRotationModeChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC);

	// Emotion
	void RegisterEmotionChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC);

	void UnRegisterEmotionChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC);
	
	// Gait Changed Event
	UFUNCTION()
	virtual void OnGaitChangedEventCallback(const FGameplayTag InTag, int32 InTagCount);

	void RegisterGaitChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC);

	void UnRegisterGaitChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC);

	// Environment

	/** Listen Environment game play tag event handle */
	TMap<FGameplayTag, FDelegateHandle> RegisteredEnvironmentGameplayTagsEventHandles;
	
	void RegisterEnvironmentChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC);

	void UnRegisterEnvironmentChangedEvent(UAbilitySystemComponent* InAbilityComponent, UNeonCharacterMovementComponentBase* InCMC);


#pragma region Task

protected:

	/** Current active locomotion status */
	ELocomotionStatus LocomotionStatus;

	/** Cached last locomotion status */
	ELocomotionStatus LastLocomotionStatus;

	/** Cached trajectory gait axis */
	/*TOptional<int32> TrajectoryGaitAxis;*/

	/** Cached trajectory gait axis */
	TOptional<FGameplayTag> TrajectoryGait;

	/** Cached trajectory locomotion status */
	TOptional<ELocomotionStatus> TrajectoryLocomotionStatus;

	/** Current active locomotion data reference */
	UPROPERTY(Transient)
	TObjectPtr<const UVMM_LocomotionData> LocomotionData;

	/** Cached last locomotion data reference */
	UPROPERTY(Transient)
	TObjectPtr<const UVMM_LocomotionData> LastLocomotionData;

public:

	/** Tick function for this task, if bTickingTask == true */
	//virtual void TickTask(float InDeltaSeconds) override;

	/** Return whether the locomotion animation can be response */
	virtual bool CanResponseMovement();

public:

	/** Set new locomotion data and cache current data asset and handle animation blending */
	UFUNCTION()
	virtual void SetLocomotionData(const UVMM_LocomotionData* InData);

	/** Set new locomotion status */
	void SetLocomotionStatus(const ELocomotionStatus& InStatus);

	/** If the current cached status is not equal to the expected status, we should reset */
	virtual void ResetSameLocomotionStatus(const ELocomotionStatus& InStatus);

	// 强制重置当前运动状态
	virtual void ForceResetLocomotionStatus(const ELocomotionStatus& InStatus);

public:

	/** Return cached locomotion montage */
	UAnimMontage* GetLocomotionMontage(const ELocomotionStatus* InStatus = nullptr) const;
	
	int32 GetLocomotionMontageNetworkID(ELocomotionStatus InStatus) const;

	/** Return cached locomotion status */ //@TODO:FZJ:没办法为了新旧兼容，先改成Virtual，之后怪物完全抽出去，就改回来
	virtual const ELocomotionStatus GetLocomotionStatus() const { return LocomotionStatus; }

#pragma endregion


#pragma region Input

protected:

	bool bIsCircle = false;

	// angle +  time
	TArray<TPair<float, float>> RecordInputs;

	bool bIsRightCircle = false;

	/** Cache response last movement input time, we will check and play turn in place animation */
	double LastResponseMovementInputTime;

	/** Return desired input angle direction. Example: Start, Pivot */
	EAngleDirection GetDesiredInputDirection(FRotator* OutRotation = nullptr) const;

	/** Return desired input angle direction. Example: Start, Pivot */
	virtual FRotator GetDesiredInputRotation() const;

	FRotator GetLastDesiredInputRotation() const;
	
	/** Response movement ability input changed callback from movement component - LocallyControlled */
	UFUNCTION()
	virtual void ResponseMovementAbility(UNeonCharacterMovementComponentBase* InMovementComp, bool InTrigger);

#pragma endregion


#pragma region Idle
	
	/** Cached start montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> IdleMontage;

	UPROPERTY(EditDefaultsOnly, Category = Relaxed)
	FVector2D EnterRelaxedTimeRange = FVector2D(5.f, 8.f);
	
	UPROPERTY()
	float RelaxedAccumulateTime = 0.f;

	UPROPERTY()
	float EntryRelaxedTime = 0.f;

	FTimerHandle RelaxedTimer;

	void OnRelaxedTimerEvent();

	virtual void TryEnterRelaxed();

	void ClearRelaxed();

#pragma endregion


#pragma region Movement

	/** Cached lock rotation input state */
	uint8 bLockRotationInput : 1;
	
	UFUNCTION()
	virtual void OnJumped();
	
	/** Response movement landed callback from character - Server/Client */
	UFUNCTION()
	virtual void OnLandedCallback(const FHitResult& Hit);

	/** Response face rotation changed, @See ACharacter::FaceRotation() - Client */
	UFUNCTION()
	virtual void OnFaceRotation(const float InDeltaSeconds, const FRotator InControlRotation);
	
	/** Response rotation mode changed callback from character - Any */
	UFUNCTION()
	virtual void OnCharacterRotationModeChanged(const ECharacterRotationMode InCharacterRotationMode, const ECharacterRotationMode InLastCharacterRotationMode);

	/** Response movement mode changed callback from character - Any */
	UFUNCTION()
	virtual void OnMovementModeChange(ACharacter* InCharacter, EMovementMode PrevMovementMode, uint8 PreviousCustomMode);

#pragma endregion


#pragma region Gait Transition

	bool bGaitChangedFromDataChanged = false;
	
	FRotator TargetGaitTransitionRotation;

	/** Response character gait state changed */
	UFUNCTION()
	virtual void OnGaitChanged(ACharacter* InCharacter);

#pragma endregion


	const FLocomotionParams* ComparePose(const TArray<const FLocomotionParams*>& MultiParams, float& OutPos) const;

#pragma region Transition


protected:

	/** Cached transition montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> TransitionMontage;
	
	/** Cached transition montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> GaitTransitionMontage;

	uint64 ResponseTransitionFrame = 0;

	/** Response play moving animation */
	virtual bool ResponseDataTransition();
	
	/** This ability is blocked if the activating actor/component has any of these tags */
	UPROPERTY(EditDefaultsOnly, Category = Tags, meta=(Categories="OwnedTagsCategory"))
	FGameplayTagContainer DataTransitionBlockedTags;

#pragma endregion


#pragma region Turn

public:

	UFUNCTION(BlueprintCallable, Category = Turn)
	void ResetResponseTurnAccumulateTime() { ResponseTurnAccumulateTime = 0.f; }

protected:

	/** Cached turn in place montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> TurnMontage;

	/** Cached turn in place montage rotation angle */
	float TurnAngle;

	/** Cached response turn accumulate time in tick , give a huge default vlue for the first turn*/
	float ResponseTurnAccumulateTime = 0.f;

	/** Return whether the change turn animation can be response */
	virtual bool CanChangeTurn(const UVMM_LocomotionData* InData, const FLocomotionParams* InParams
		, bool* OutResult = nullptr, float* OutBlendTime = nullptr);
	
	/** Update play turn in place animation */
	virtual bool UpdateTurnInPlace(const float InDeltaSeconds);

	/** Response play turn in place animation */
	virtual bool ResponseTurnInPlace(const FGameplayTag& InGait, const EAngleDirection& InDirection);


#pragma endregion

	TMap<ELocomotionStatus, TPair<TObjectPtr<UAnimMontage>, int32>> LocomotionMontages;

#pragma region Start

protected:
	
	UPROPERTY(EditDefaultsOnly, Category = Config)
	FGameplayTag IgnoreStartTag;
		
	UPROPERTY(Transient)
	int32 IgnoreStartTagCount = 0;

	FVirtualSkillParamsGroup StartSkillParamsGroup;

	UPROPERTY(Transient)
	int32 StartFootIndex = 0;
		
	UPROPERTY(Transient)
	double StartMontageTime = 0.f;

	FRotator TargetStartRotation;

	/** Cached start montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> StartMontage;

	/** Cached start montage direction */
	UPROPERTY(Transient)
	EAngleDirection StartMontageDirection;
	
	/** Cached start montage direction */
	UPROPERTY(Transient)
	EInputDirection ActivatedInputDirection;

	virtual void OnIgnoreStartGameplayEventCallback(const FGameplayTag InTag, int32 InTagCount);
	
	/** Response play start animation */
	virtual bool ResponseMovementStart(const FGameplayTag& InGait, const EAngleDirection& InFaceDirection, const ECardinalDirection& InDirection);

	int32 GetStartMontageFootIndex() const;

#pragma endregion

#pragma region Emotion

protected:


	
	void OnEmotionChangedEventCallback(const FGameplayTag InTag, int32 InTagCount);

	FTimerHandle AutoCheckEmotionTimer;

#pragma endregion


#pragma region Moving

protected:


	//UPROPERTY(EditDefaultsOnly, Category = Emotion)
	//FGameplayTag EmotionTag = ;

	//UPROPERTY(EditDefaultsOnly, Category = Emotion)
	//FVector2D MovementLoop_Emotion_Interval = FVector2D(5.f,5.f);

	/** Cached moving montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> MovingMontage;

	/** Cached record moving montages, We should avoid repeating too many animations, or we should revive them */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimMontage>> RecordMovingMontages;

	/** Return whether the change moving animation can be response */
	/** 检查是否允许变更移动状态 */
	virtual bool CanResponseChangeMoving(const UVMM_LocomotionData* InData, const FLocomotionParams* InParams
		, bool* OutResult = nullptr, float* OutBlendTime = nullptr);

	/** Response play moving animation */
	/** 响应移动循环逻辑，处理动画蒙太奇创建、姿态匹配与播放流程 */
	virtual bool ResponseMovementLoop(const FGameplayTag& InGait, const ECardinalDirection& InDirection);


	/** Updates circle movement state dynamically based on input rotation and locomotion configuration. */
	/** 基于输入旋转和运动配置，动态更新移动弧形状态 */
	virtual bool UpdateMovementCircle(float InDeltaSeconds);
	
	/** Triggers circle movement animation (clockwise/counterclockwise) based on input direction and locomotion state. */
	/** 基于输入方向和运动状态，触发移动循环动画（顺时针/逆时针） */
	virtual bool ResponseMovementCircle(bool RightCircle);

protected:

	// Cache Sprint Total Time
	double SprintAccumulateTime;



#pragma endregion

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> CircleMontage;

	bool IsAnimatedRightCircelDirection = false;

#pragma region Environment

protected:
	virtual void OnEnvironmentChangedEventCallback(const FGameplayTag InTag, int32 InTagCount);

#pragma endregion

#pragma region Pivot

protected:

	/** Cached pivot montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> PivotMontage;

	FRotator TargetPivotRotation;

	/** Cached response pivot time in event */
	double ResponsePivotTime;

	/** Cached response pivot accumulate time in tick */
	float ResponsePivotAccumulateTime;

	/** Update play pivot animation */
	virtual bool UpdateMovementPivot(const float InDeltaSeconds = 0.f, ECardinalDirection* InLastDirection = nullptr);

	/** Response play pivot animation */
	virtual bool ResponseMovementPivot(const FGameplayTag& InGait, const EAngleDirection& InFaceDirection, const ECardinalDirection& InDirection);

#pragma endregion


#pragma region Stop

protected:

	UPROPERTY(EditDefaultsOnly, Category = Tags, meta=(Categories="OwnedTagsCategory"))
	FGameplayTagContainer Anim_BlockedStopTags;

	/** Cached stop montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> StopMontage;
	
	FDelegateHandle EarlyStopBlendOutEventHandle;
	FTimerHandle AutoStopTimerHandle;

	UFUNCTION()
	void OnAutoStopTimerEvent();

	/** Response play stop animation */
	virtual bool ResponseMovementStop(const FGameplayTag& InGait, const ECardinalDirection& InDirection);

	/** Response early blend out event from animation */
	virtual void OnEarlyStopBlendOutEvent(FGameplayTag InEventTag, const FGameplayEventData* InPayload);
	
	virtual float GetAcceptableRadius(bool bIsMaxDist);

#pragma endregion


#pragma region Jump

protected:
	FGameplayTag JumpStartGait;

	// 在JumpLand状态时记录，Stop状态时清除。
	FGameplayTag JumpLandGait;
	
	UPROPERTY(Transient)
	EAngleDirection JumpMontageDirection;
	
	/** Cached jump montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> JumpMontage;

	/** Response play jump animation */
	virtual bool ResponseMovementJump(UNeonCharacterMovementComponentBase* InMovementComp, const ELocomotionStatus InStatus);

	/** Validate jump preconditions including character and locomotion data */
	bool ValidateJumpPreconditions(UNeonCharacterMovementComponentBase* InMovementComp);

	void HandleJumpLandEvent(const FGameplayEventData* Payload);

	FDelegateHandle JumpLandEventHandle;

	/** Handle pivot animation for jump land states */
	bool HandlePivotAnimation(UNeonCharacterMovementComponentBase* InMovementComp, 
		const ELocomotionStatus InStatus);

	/** Get and calculate movement parameters */
	void GetMovementParameters(UNeonCharacterMovementComponentBase* InMovementComp,
		const ELocomotionStatus InStatus,
		FGameplayTag& OutGait,
		EAngleDirection& OutMoveFootDirection,
		ECardinalDirection& OutMoveDirection, 
		EInputDirection& OutInputDirection);

	/** Get jump animation parameters */
	virtual const FLocomotionParams* GetJumpParams(const ELocomotionStatus InStatus, float& InStartPosition);

	/** Handle special jump state transitions */
	bool HandleSpecialJumpTransitions(UNeonCharacterMovementComponentBase* InMovementComp,
		const ELocomotionStatus InStatus);
	void WarpJumping(ELocomotionStatus InStatus, const FLocomotionParams* JumpParams, UAnimInstance* theAnimInstance);

	/** Setup and play jump montage */
	bool SetupAndPlayJumpMontage(const ELocomotionStatus InStatus,
	                             const FLocomotionParams* JumpParams,
	                             const EInputDirection& InputDirection, const float& InStartPosition);

	/** Handle jump status effects and movement modes */
	void HandleJumpStatusEffects(UNeonCharacterMovementComponentBase* InMovementComp,
		const ELocomotionStatus InStatus);

#pragma endregion


#pragma region Foot Position

protected:

	/** Return foot index from last locomotion animation */
	int32 GetFootPosition();

#pragma endregion

#pragma region StateUpdate
	UFUNCTION()
	void OnLocomotionStateUpdate(ACharacter* Character);
#pragma endregion

#pragma region Montage

	/**
	 * Called when an external montage starts playing
	 * 当外部蒙太奇开始播放时调用
	 *  
	 * @param InMontage The montage that started playing 开始播放的蒙太奇
	 */
	UFUNCTION()
	virtual void OnExternalMontageStartedvent(UAnimMontage* InMontage);
	
	/**
     * Called when an external montage starts blending out
     * 当外部蒙太奇开始混合淡出时调用
     * 
     * @param InMontage The montage that is blending out 正在混合淡出的蒙太奇
     * @param bInterrupted Whether the montage was interrupted 蒙太奇是否被中断
     */
	UFUNCTION()
	virtual void OnExternalMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted);

#pragma endregion
};

UCLASS()
class UAnimNotify_StartMovingTimer : public UAnimNotify
{
	GENERATED_UCLASS_BODY()

public:

	UAnimNotify_StartMovingTimer();

	UPROPERTY(EditAnywhere, Category = AnimNotify)
	/*EMovementGait GaitMode;*/
	FGameplayTag GaitMode;

	// Begin UAnimNotify interface
	virtual FString GetNotifyName_Implementation() const override;
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	// End UAnimNotify interface

};

UCLASS()
class NEONGAME_API UAnimNotifyState_JumpLand : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UAnimNotifyState_JumpLand();

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

private:
	bool bHasExecutedStop;
};
