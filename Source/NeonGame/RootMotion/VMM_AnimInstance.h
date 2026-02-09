// Copyright 2021-2022 yeqing. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DataRegistryId.h"
#include "GameplayTagContainer.h"
#include "VMM_Types.h"
#include "Animation/AnimInstance.h"
#include "Animation/BoneSocketReference.h"
#include "Interfaces/Interface_BoneReferenceSkeletonProvider.h"
#include "Animation/InputScaleBias.h"
#include "../Weapons/NeonWeaponDefine.h"
#include "Animation/PoseSnapshot.h"
#include "Tools/MontageInterruptTool/MontageSlotInterruptDataAsset.h"
#include "Animation/AnimMontage.h"
#include "Curves/CurveFloat.h"
#include "VMM_AnimInstance.generated.h"

class UVMM_GameplayAbility_Locomotion;
class UNeonHeroHitComponent;
class UNeonShootWeaponDataAsset;
class AVMM_Character;
class UVMM_LocomotionData;
class UVMM_CharacterMovementComponent;
class UAnimSequence;
class UNeonCharacterMovementComponentBase;
class ALyraCharacter;
class ANeonCharacterBase;
struct FAnimMontageInstance;
class ULyraWeaponInstance;
class UNeonWeaponStateComponent;
class ULyraEquipmentInstance;
class UAbilitySystemComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLocomotionDataSignature, const UVMM_LocomotionData*, Data);

/**
 * 
 */
UCLASS()
class NEONGAME_API UVMM_AnimInstance : public UAnimInstance, public IBoneReferenceSkeletonProvider
{
	GENERATED_UCLASS_BODY()

public:

#pragma region Editor

#if WITH_EDITORONLY_DATA
	/** Using editor style */
	UPROPERTY(EditDefaultsOnly, Category = Editor)
	TObjectPtr<USkeleton> EditorSkeleton;
#endif // WITH_EDITORONLY_DATA

	/** Return desired animation skeleton */
	class USkeleton* GetSkeleton(bool& bInvalidSkeletonIsError) override { bInvalidSkeletonIsError = false; return CurrentSkeleton; }

#pragma endregion


#pragma region Owner

public:

	/** Anim Instance belongs to */
	UPROPERTY(Transient, DuplicateTransient)
	TObjectPtr<ANeonCharacterBase> CharacterOwner;

	/** Custom character movement component reference */
	UPROPERTY(Transient, DuplicateTransient)
	TObjectPtr<UNeonCharacterMovementComponentBase> CharacterMovementComp;
	
	UPROPERTY(Transient, DuplicateTransient)
	TObjectPtr<class UMotionWarpingComponent> WarpingComponent;

	/** Cached weapon state component reference */
	UPROPERTY(Transient, DuplicateTransient)
	TObjectPtr<class UNeonWeaponStateComponent> WeaponStateComponent;
	
	// the below functions are the native overrides for each phase
	// Native initialization override point
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUninitializeAnimation() override;
	
	TMap<int32, uint64> MontagesRecord;
	TMap<int32, TArray<const struct FAnimNotifyEvent*>> MontagesPredictionNotifies;

	UFUNCTION()
	virtual void OnMontageStartedCallback(UAnimMontage* MontageToPlay);
	UFUNCTION()
	virtual void OnMontageBlendingOutStarted(UAnimMontage* InMontage, bool bInterrupted);
	
	// 如果成功删除蒙太奇通知预测键，则认为已经执行了预测逻辑，不需要再执行NotifyBegin
	virtual void AddMontagePredictionKey(UAnimSequenceBase* InAnimAsset, const struct FAnimNotifyEvent* InNotifyEvent);
	virtual bool RemoveMontagePredictionKey(UAnimSequenceBase* InAnimAsset, const struct FAnimNotifyEvent* InNotifyEvent);
	
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativePostEvaluateAnimation() override;
	virtual void Montage_Advance(float InDeltaSeconds) override;
	virtual void OnMontageInstanceStopped(FAnimMontageInstance & StoppedMontageInstance) override;


public:
	virtual void ProcessVirtualRootMotion(float DeltaSeconds, FAnimMontageInstance* MontageInstance, FTransform& OutRootTransform) override;

	UFUNCTION()
	virtual void OnMovementModeChange(ACharacter * Character, EMovementMode PrevMovementMode, uint8 PreviousCustomMode);

	UFUNCTION()
	virtual void OnWeaponComponentLoaded(UNeonWeaponStateComponent* InWeaponStateComponent);
	UFUNCTION()
	virtual void OnWeaponChanged(ULyraWeaponInstance* OldWeaponInstance, ULyraWeaponInstance* NewWeaponInstance);

	UFUNCTION()
	virtual void OnEquipmengInstanceChanged(ALyraCharacter* Character, ULyraEquipmentInstance* OldEquipmentInstance, ULyraEquipmentInstance* NewEquipmentInstance);



	/** 技能AO Tag变化回调 */
	UFUNCTION()
	void OnSkillAimOffsetTagChanged(const FGameplayTag InTag, int32 InTagCount);

	/** AS接口 注册技能AO */
	UFUNCTION(BlueprintCallable, Category = "Aim Offset")
	void RegisterSkillAimOffset(FGameplayTag InTag, UBlendSpace* InAimOffset);

	/** AS接口 注销技能AO */
	UFUNCTION(BlueprintCallable, Category = "Aim Offset")
	void UnregisterSkillAimOffset(FGameplayTag InTag);

	UFUNCTION()
	void OnCharacterStateChangeEvent(ENeonCharacterState State, bool bValue);

	// 用于延迟下一帧清空的瞬时状态
	TPair<uint64, bool> bAnimatedPreFire = {0, false};

#pragma endregion


#pragma region Eye

protected:

	/** First person camera bone reference */
	UPROPERTY(EditDefaultsOnly, Category = "Eye")
	FSocketReference EyeSocketReference;

public:

	/** Return eye view location */
	virtual FVector GetEyeLocation() const;

	/** Return eye socket name */
	FORCEINLINE const FName& GetEyeSocketName() const { return EyeSocketReference.SocketName; }

#pragma endregion


#pragma region Data

protected:

	/** Initialize animation style registry id */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Data")
	FDataRegistryId InitAnimRegistryId;

	/** Active animation style registry id */
	UPROPERTY(Transient)
	FDataRegistryId AnimRegistryId;

	/** Active animation dataset */
	UPROPERTY(Transient)
	FMotionAnimDataset AnimDataset;

	/** Current active locomotion data reference */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	TObjectPtr<const UVMM_LocomotionData> FutureLocomotionData;

	/** Current active locomotion data reference */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	TObjectPtr<const UVMM_LocomotionData> PreviousLocomotionData;
		
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UAnimSequence> FutureBasePose;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UAnimSequence> PreviousBasPose;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UBlendSpace> FutureAimOffset;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Data")
	TObjectPtr<UBlendSpace> PreviousAimOffset;

public:

	UFUNCTION(BlueprintNativeEvent, Category = "Root")
	FRotator GetRootRotation() const;

public:

	/** Initialize default animation registry id */
	virtual bool InitializeAnimRegistryId();

	/** Set new data registry id and cache current and find desired animations */
	virtual bool SetAnimRegistryId(const FDataRegistryId& InRegistryId);

	/** Update locomotion data from cached animation dataset */
	virtual bool UpdateLocomotionData();

	/** 更新运动数据的预测标签版本，时序在ASC同步之前 */
	virtual bool UpdateLocomotionDataWithPredictedTags(const FGameplayTagContainer& PredictedTags);

	/** Set new locomotion data and cache current data asset and handle animation blending */
	virtual void SetLocomotionData(const UVMM_LocomotionData* InData);

	/*-----------------------------------------------------------------------------
		Blueprint Callable.
	-----------------------------------------------------------------------------*/

	/** Set new data registry id and cache current and find desired animations */
	UFUNCTION(BlueprintCallable, Category = "Data", meta = (DisplayName = "Set Anim Registry Id"))
	bool K2_SetAnimRegistryId(FDataRegistryId InRegistryId) { return SetAnimRegistryId(InRegistryId); }

public:

	/** Locomotion data delegates */
	FLocomotionDataSignature LocomotionDataDelegate;

	/** Return cached locomotion data reference */
	FORCEINLINE const UVMM_LocomotionData* GetLocomotionData() const { return bIsPreviousLayer ? PreviousLocomotionData : FutureLocomotionData; }

	/** Return cached last locomotion data reference */
	FORCEINLINE const UVMM_LocomotionData* GetLastLocomotionData() const { return !bIsPreviousLayer ? PreviousLocomotionData : FutureLocomotionData; }

public:

	/** Returns the character locomotion gait axis range */
	/*const FIntPoint GetGaitAxisRange() const;*/
	const FGameplayTag GetCurrentGait() const;

	/** Return future base pose animation asset */
	UFUNCTION(BlueprintPure, Category = Animation)
	UAnimSequence* GetFutureBasePose() const;

	/** Return future aim offset animation asset */
	UFUNCTION(BlueprintPure, Category = Animation)
	UBlendSpace* GetFutureAimOffset() const;

	UFUNCTION(BlueprintCallable, Category = Animation)
	void SetCustomBasePose(UAnimSequence* BasePose);
		
	UFUNCTION(BlueprintCallable, Category = Animation)
	void SetCustomAimOffset(UBlendSpace* AimOffset);
		
	UPROPERTY()
	FWeaponOverlayPoseData DefaultOverlayPoseData;

	UFUNCTION(BlueprintPure, Category = Animation, meta = (BlueprintThreadSafe))
	const FWeaponOverlayPoseData& GetFutureOverlayPoseData() const;
			
	UFUNCTION(BlueprintPure, Category = Animation, meta = (BlueprintThreadSafe))
	const FWeaponOverlayPoseData& GetPreviousOverlayPoseData() const;

	UFUNCTION(BlueprintPure, Category = Animation, meta = (BlueprintThreadSafe))
	FVector GetFutureOverlayPoseOffset() const;
			
	UFUNCTION(BlueprintPure, Category = Animation, meta = (BlueprintThreadSafe))
	FVector GetPreviousOverlayPoseOffset() const;

	/** Return future aim offset animation asset */
	UFUNCTION(BlueprintPure, Category = Animation)
	UBlendSpace* GetFutureOverlayAimOffset() const;
			
	UFUNCTION(BlueprintPure, Category = Animation)
	float GetFutureOverlayMotionWeight() const;

	/** Return future rotation offset animation asset */
	UFUNCTION(BlueprintPure, Category = Animation)
	UBlendSpace* GetFutureRotationOffset() const;

	/** Return future Slope offset animation asset */
	UFUNCTION(BlueprintPure, Category = Animation)
	UBlendSpace* GetFutureSlopeOffset() const;

	UFUNCTION(BlueprintPure, Category = Animation)
	UAnimSequence* GetCurrentBasePose() const;
	
	/** Return previous base pose animation asset */
	UFUNCTION(BlueprintPure, Category = Animation)
	UAnimSequence* GetPreviousBasePose() const;
	
	UFUNCTION(BlueprintPure, Category = Animation)
	UBlendSpace* GetPreviousBasePoseSpace() const;
		
	UFUNCTION(BlueprintPure, Category = Animation)
	UBlendSpace* GetFutureBasePoseSpace() const;
	
	UFUNCTION(BlueprintPure, Category = Animation)
	bool HasFutureBasePoseSpace() const;
		
	UFUNCTION(BlueprintPure, Category = Animation)
	bool HasPreviousBasePoseSpace() const;

	/** Return future aim offset animation asset */
	UFUNCTION(BlueprintPure, Category = Animation)
	UBlendSpace* GetPreviousAimOffset() const;
		
	UFUNCTION(BlueprintPure, Category = Animation)
	float GetPreviousOverlayMotionWeight() const;
			
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (BlueprintThreadSafe))
	const FName GetPreivousOverlayPoseMaskName() const;
				
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (BlueprintThreadSafe))
	const float GetPreivousOverlayPoseCopyMotionWeight() const;

	/** Return future aim offset animation asset */
	UFUNCTION(BlueprintPure, Category = Animation)
	UBlendSpace* GetPreviousOverlayAimOffset() const;
	
	/** Get Currently active montage instance.
		Note that there might be multiple Active at the same time. This will only return the first active one it finds. **/
	FAnimMontageInstance* GetActiveInstanceForSlotName(FName SlotName) const;
		
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Montage Params")
	FName OverlayPoseWeightName = "OverlayPoseWeight";

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Montage Params")
	FName AimOffsetWeightName = "AimOffsetWeight";

	// @TODO
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Montage Params")
	FName DefaultDynamicAimOffsetSlotName = "LowerBodySlot";

	UFUNCTION(BlueprintPure, Category = Animation)
	UAnimSequence* GetDynamicBasePose(const UVMM_LocomotionData* Data, FName SlotName) const;
	
	/** Return future aim offset animation asset */
	UFUNCTION(BlueprintPure, Category = Animation)
	UBlendSpace* GetDynamicAimOffset(const UVMM_LocomotionData* Data, FName SlotName) const;

	/** Return Previous rotation offset animation asset */
	UFUNCTION(BlueprintPure, Category = Animation)
	UBlendSpace* GetPreviousRotationOffset() const;

	/** Return Previous Slope offset animation asset */
	UFUNCTION(BlueprintPure, Category = Animation)
	UBlendSpace* GetPreviousSlopeOffset() const;

	FORCEINLINE const UAnimSequence* GetBasePose() const { return bIsPreviousLayer ? GetPreviousBasePose() : GetFutureBasePose(); }
	FORCEINLINE const UBlendSpace* GetAimOffset() const { return bIsPreviousLayer ? GetPreviousAimOffset() : GetFutureAimOffset(); }

#pragma endregion


#pragma region State

protected:

	/** Response character stance state changed */
	UFUNCTION()
	virtual void OnStanceChanged(ACharacter* InCharacter);
	
	/** Listen game play tag event handle */
	TMap<FGameplayTag, FDelegateHandle> RegisteredGameplayTagsEventHandles;

	/** Rotation mode gameplay tags event handle */
	TMap<FGameplayTag, FDelegateHandle> RegisteredRotationModeTagsEventHandles;

	// Stance Changed Event
	UFUNCTION()
	virtual void OnStanceChangedEventCallback(const FGameplayTag InTag, int32 InTagCount);

	void RegisterStanceChangedEvent(UAbilitySystemComponent* InAbilityComponent, ANeonCharacterBase* InCharacter);

	void UnRegisterStanceChangedEvent(UAbilitySystemComponent* InAbilityComponent, ANeonCharacterBase* InCharacter);

	// Rotation Mode Changed Event (via GameplayTag)
	UFUNCTION()
	virtual void OnRotationModeChangedEventCallback(const FGameplayTag InTag, int32 InTagCount);

	void RegisterRotationModeChangedEvent(UAbilitySystemComponent* InAbilityComponent, ANeonCharacterBase* InCharacter);

	void UnRegisterRotationModeChangedEvent(UAbilitySystemComponent* InAbilityComponent, ANeonCharacterBase* InCharacter);

#pragma endregion


#pragma region Pose Layer

protected:

	/** Flag is first person - Locally */
	bool bIsFirstPerson;

public:

	/** Set first person mode */
	virtual void SetFirstPersonMode(bool InState);

	/** Set first person mode - Blueprint */
	UFUNCTION(BlueprintImplementableEvent, Category = "First Person", meta = (DisplayName = "Set First Person Mode"))
	void K2_SetFirstPersonMode(bool InState);

#pragma endregion


#pragma region Animation Layer

protected:

	/** Flag animation layer is previous or future */
	UPROPERTY(BlueprintReadOnly, Category = "State")
	uint8 bIsPreviousLayer : 1;

	/** Flag animation layer weight */
	float AnimLayerWeight = 0.f;
	
	/** Flag animation layer weight */
	FVector2d TargetAnimLayerWeightRange = FVector2d(0.f, 0.f);

	/** Flag animation layer weight */
	float LastAnimLayerWeight = 1.f;

	FTimerHandle ToggleAnimLayerTimerHandle;

public:

	/** Revert to the current weight value */
	UFUNCTION(BlueprintCallable, Category = AnimLayer)
	virtual void ToggleAnimLayer();
	
	UFUNCTION(BlueprintCallable, Category = AnimLayer)
	virtual void LerpAnimLayerWeight(float Alpha);
			
	UFUNCTION(BlueprintCallable, Category = AnimLayer)
	virtual void PredictAnimLayerWeight();
		
	UFUNCTION(BlueprintPure, Category = AnimLayer)
	bool IsFullAnimLayerWeight() const;

public:

	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (BlueprintThreadSafe))
	bool IsMoving() const;
	
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (BlueprintThreadSafe))
	bool HasMovingInput() const;

	/** Return the previous body layer condition */
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (NotBlueprintThreadSafe))
	FORCEINLINE bool IsPreviousLayerWeight() const { return bIsPreviousLayer; }

	/** Return the previous body layer weight */
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (NotBlueprintThreadSafe))
	float GetPreviousLayerWeight() const;
	
	/** Return the previous body layer weight */
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (NotBlueprintThreadSafe))
	float GetAimPreviousLayerWeight() const;

	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (NotBlueprintThreadSafe))
	float GetOverlayPreviousLayerWeight() const;
	
	UFUNCTION(BlueprintPure,Category =AnimLayer, meta = (NotBlueprintThreadSafe))
	float GetPostAOLayerWeight() const;
	
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (BlueprintThreadSafe))
	bool IsHoldingGrenade() const;

#pragma endregion


#pragma region Lower Body Layer

protected:

	/** Cached lower body montage slot weight */
	UPROPERTY(Transient)
	float LowerBodyLayerWeight;

	/** Cached lower body layer inverse upper layer weight */
	UPROPERTY(Transient)
	float LowerBodyLayerInverseUpperLayerWeight;

	/** Cached lower body montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> LowerBodyMontage;

	/** Cached lower body foot lock transition montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> LowerBodyLockMontage;

public:

	/** Lower body montage slot data */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lower Body", meta = (CustomizeProperty))
	FSkillMontageSlotData LowerBodySlotData;

public:

	/** Set lower body montage reference */
	void SetLowerBodyMontage(UAnimMontage* InMontage);

	/** Set lower body foot lock transition montage reference */
	void SetLowerBodyLockMontage(UAnimMontage* InMontage);

	/** Return the montage is lower body layer condition */
	bool IsLowerBodyLayerMontage(UAnimMontage* InMontage) const;
	bool IsLowerBodyLayerMontageSlot(const TArray<FName>& InSlotsName) const;

	/** Return lower body montage play state from  AnimInstance */
	virtual bool IsPlayingLowerBodyMontage(const bool InActiveMontage = true);

public:

	/** Return the lower body montage reference */
	FORCEINLINE UAnimMontage* GetLowerBodyMontage() const { return LowerBodyMontage; }

	/** Return the lower body lock montage reference */
	FORCEINLINE UAnimMontage* GetLowerBodyLockMontage() const { return LowerBodyLockMontage; }

	/** Return the lower body layer weight */
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (NotBlueprintThreadSafe))
	FORCEINLINE float GetLowerBodyLayerWeight() const { return LowerBodyLayerWeight; }

	/** Return the lower body layer inverse upper body weight */
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (NotBlueprintThreadSafe))
	FORCEINLINE float GetLowerBodyLayerInverseUpperLayerWeight() const { return LowerBodyLayerInverseUpperLayerWeight; }

#pragma endregion

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dynamic")
	float DynamicLayerWeight = 0.f;

#pragma region Upper Body Layer

protected:

	/** Cached lower body montage slot weight */
	UPROPERTY(Transient)
	float UpperBodyLayerWeight;

	/** Cached upper body montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> UpperBodyMontage;

	/** Cached ignore other body montage as upper */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> UpperIgnoreBodyMontage;

public:

	/** Upper body montage slot data */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Upper Body", meta = (CustomizeProperty))
	FSkillMontageSlotData UpperBodySlotData;

public:

	/** Set upper body montage reference */
	void SetUpperBodyMontage(UAnimMontage* InMontage);

	/** Set ignore calculate other body montage reference */
	void SetUpperIgnoreBodyMontage(UAnimMontage* InMontage);

	/** Return the montage is upper body layer condition */
	bool IsUpperBodyLayerMontage(UAnimMontage* InMontage) const;
	bool IsUpperBodyLayerMontageSlot(const TArray<FName>& InSlotsName) const;

	/** Return upper body montage play state from  AnimInstance */
	virtual bool IsPlayingUpperBodyMontage(const bool InActiveMontage = true);
	UFUNCTION(BlueprintPure, Category = Montage, meta = (BlueprintThreadSafe))
	virtual bool UseUpperLayer();
	UFUNCTION(BlueprintPure, Category = Montage, meta = (BlueprintThreadSafe))
	virtual bool UseMovingUpperLayer();

public:

	/** Return the upper body layer weight */
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (NotBlueprintThreadSafe))
	FORCEINLINE float GetUpperBodyLayerWeight() const { return UpperBodyLayerWeight; }

	/** Return the upper body montage reference */
	FORCEINLINE UAnimMontage* GetUpperBodyMontage() const { return UpperBodyMontage; }

#pragma endregion


#pragma region Whole Body Layer

protected:

	/** Cached lower body montage slot weight */
	UPROPERTY(Transient)
	float WholeBodyLayerWeight;

	/** Cached whole body montage */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> WholeBodyMontage;

public:

	/** Whole body montage slot data */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Whole Body", meta = (CustomizeProperty))
	FSkillMontageSlotData WholeBodySlotData;

public:


	/** Set whole body montage reference */
	void SetWholeBodyMontage(UAnimMontage* InMontage);

	/** Return the montage is whole body layer condition */
	bool IsWholeBodyLayerMontage(UAnimMontage* InMontage) const;
	bool IsWholeBodyLayerMontageSlot(const TArray<FName>& InSlotsName) const;

	/** Return whole body montage play state from  AnimInstance */
	virtual bool IsPlayingWholeBodyMontage(const bool InActiveMontage = true);

public:

	/** Return the whole body layer weight */
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (NotBlueprintThreadSafe))
	FORCEINLINE float GetWholeBodyLayerWeight() const { return WholeBodyLayerWeight; }

	/** Return the whole body montage reference */
	FORCEINLINE UAnimMontage* GetWholeBodyMontage() const { return WholeBodyMontage; }

#pragma endregion


#pragma region View

public:

	/** Flag whether to enable aim offset */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim Offset")
	uint8 bEnableAimOffset : 1;
	
	/** Flag whether to enable aim offset */
	UPROPERTY(EditDefaultsOnly, Category = "Aim Offset", meta = (EditCondition = "bEnableAimOffset"))
	uint8 bNormalizedAimOffset : 1;

	/** Current aim offset weight */
	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset", meta = (EditCondition = "bEnableAimOffset"))
	float AimOffsetWeight;

	/** Cached desired aim offset weight */
	UPROPERTY(EditDefaultsOnly, Category = "Aim Offset", meta = (EditCondition = "bEnableAimOffset"))
	float DesiredAimOffsetWeight;
	
	/** Aim offset blend input 2d, Yaw - Pitch */
	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset", meta = (EditCondition = "bEnableAimOffset"))
	FInputScaleBiasClamp NormalizedOffsetMapping;

	/** Aim offset blend input 2d, Yaw - Pitch */
	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset", meta = (EditCondition = "bEnableAimOffset"))
	FVector2D NormalizedOffsetBlendInput;

	/** Raw aim offset blend input 2d before smoothing, Yaw - Pitch */
	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset", meta = (EditCondition = "bEnableAimOffset"))
	FVector2D AimOffsetBlendInput;

	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset", meta = (EditCondition = "bEnableAimOffset"))
	FVector2D PrevAimOffsetBlendInput;
	
	/** Flag to ignore smooth aim offset for immediate response */
	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset", meta = (EditCondition = "bEnableAimOffset"))
	bool bIgnoreSmoothAimOffset;

	/** Aim offset interp speed */
	UPROPERTY(EditDefaultsOnly, Category = "Aim Offset", meta = (EditCondition = "bEnableAimOffset"))
	float AimOffsetInterpSpeed;

	/** Aim offset weight interp speed */
	UPROPERTY(EditDefaultsOnly, Category = "Aim Offset", meta = (EditCondition = "bEnableAimOffset"))
	float AimOffsetWeightInterpSpeed;

	/** GameplayTag到AimOffset的映射表 */
	UPROPERTY()
	TMap<FGameplayTag, TObjectPtr<UBlendSpace>> SkillAimOffsetMap;

	TOptional<float> AimOffsetPreviousLayerWeight;

	/*Look & AO 有关设置*/
	/** 当前激活技能的AO资源缓存 */
	UPROPERTY()
	TObjectPtr<UBlendSpace> CachedActiveSkillAimOffset = nullptr;



	/** 用于计算AO的稳定原点（避免Socket动画导致的抖动） */
	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset")
	FVector StableAOOrigin;

	
	
	

public:

	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset")
	bool bUpdateAimOffsetBlendInput = true;

	/** Flag animation layer weight */
	float AimOffsetLayerWeight;
	
	/** Is AO currently actively interpolating */
	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset")
	bool bIsAOActivelyInterpolating = false;

public:
	/** Dynamic IDLE PlayRate value for direct use in AnimGraph */
	UPROPERTY(BlueprintReadOnly, Category = "Aim Offset")
	float DynamicIdlePlayRate = 1.0f;

	/** Get Dynamic IDLE PlayRate */
	UFUNCTION(BlueprintPure, Category = "Aim Offset", meta = (BlueprintThreadSafe))
	float GetDynamicIdlePlayRate() const;

	/** Calculate view rotation */
	virtual void CalculateViewRotation(const float InDeltaSeconds, bool bForceUpdate = false);

	UNeonShootWeaponDataAsset* GetActiveWeaponData() const;

private:



public:

	float CurrentDistance;

	TOptional<FRotator> DesiredLookingRotation;
	TOptional<FRotator> DesiredCharacterRotation;
	TOptional<float> DesiredAimOffsetSpeed;

	/** Flag indicating if rotation mode just changed (for fast interpolation) */
	bool bRotationModeJustChanged = false;

	/** Timer tracking how long since rotation mode changed */
	float RotationModeChangedTimer = 0.0f;

public:
	bool ResetAimOffsetToDirection(EAngleDirection InputDirection);
	
	/** Set flag to ignore smooth aim offset for immediate response (only affects next frame) */
	UFUNCTION(BlueprintCallable, Category = "Aim Offset")
	void SetIgnoreSmoothAimOffset(bool bIgnore) { bIgnoreSmoothAimOffset = bIgnore; }
	
	//UPROPERTY(BlueprintReadOnly, Category = "Prone")
	//TMap<EInputDirection, TObjectPtr<UAnimSequence>> DynamicPoseDirectionMap;
		
	EInputDirection GetPoseDirection() const;

#pragma endregion


#pragma region Rotation

protected:

	/** Cached character rotation from last updated */
	UPROPERTY(Transient)
	FRotator LastCharacterRotation;

	/** Max additive rotation yaw angle range */
	UPROPERTY(EditDefaultsOnly, Category = "Rotation")
	FVector2D RotationYawOffsetRange;

	/** Rotation offset of the current frame from the previous frame */
	UPROPERTY(BlueprintReadOnly, Category = "Rotation")
	FVector2D RotationOffset;

	/** Rotation offset alpha of the current frame from the previous frame */
	UPROPERTY(BlueprintReadOnly, Category = "Rotation")
	float RotationOffsetAlpha;

	/** Return rotation offset additive alpha */
	virtual float GetRotationOffsetAlpha();

	/** Calculate rotation offset in the frame */
	virtual void CalculateRotationOffset(const float& InDeltaSeconds);

#pragma endregion


	UFUNCTION(BlueprintCallable, Category = RootMotion)
	void SimulateRootMotion(float DeltaSeconds, const FTransform& LocalRootMotionTransform);


	
#pragma region Overlay


public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	float OverlayPoseWeight = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	bool bIsHipState = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	float HipStateWeight = 0.f;
		
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	float HipStateWeightSpeed = 5.f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	bool bEnableIK = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	bool bEnableOverlayPose = false;

	/* 该变量用于动态设置OverlayPose开启关闭，例如用于抬枪动画混入时先关闭OverlayPose，避免手部姿势不正常混入。默认为开启 */
	// TODO: Remove this when remove `ANS_OverlayPose` BP
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay", meta=(DeprecatedProperty, DeprecationMessage="This is deprecated"))
	bool bAllowOverlayPose = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	int32 bUpdateLayerWeight = 0;
	
	TOptional<float> OverlayPreviousLayerWeight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay", meta = (EditCondition = "bEnableOverlayPose", ForceInlineRow))
	TMap<TObjectPtr<UAnimSequence>, FWeaponOverlayPoseData> OverlayPoses;

	// 通过配置匍匐的不同BasePose来映射相同的base pose, 以便在OverlayPose中使用
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay", meta = (ForceInlineRow))
	TMap<TObjectPtr<UAnimSequence>, TObjectPtr<UAnimSequence>> DynamicOverlayBasePoses;
	
	/** 监听的Tag列表 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameplayTag")
	TArray<FGameplayTag> MonitoredTags;

	/** 手雷Tag */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameplayTag")
	FGameplayTag GrenadeTag;

	/** 查询是否持有指定Tag（O(1)查询，线程安全） */
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (BlueprintThreadSafe))
	bool HasMonitoredTag(const FGameplayTag& Tag) const;
	
	const FWeaponOverlayPoseData* GetOverlayPoseData() const;
	
	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (BlueprintThreadSafe))
	bool IsEnableOverlayPose() const;

	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (BlueprintThreadSafe))
	const UAnimSequence* GetOverlayPose() const;

	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (BlueprintThreadSafe))
	UBlendSpace* GetOverlayAimOffset() const;

	UFUNCTION(BlueprintPure, Category = AnimLayer, meta = (BlueprintThreadSafe))
	const FName GetOverlayPoseMaskName() const;

	//Overlay Offset编辑器开关
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Edit Overlay Offset")
	uint8 bEditOverlayOffset : 1;

private:
	// Tag状态缓存：Key=Tag, Value=bool
	TMap<FGameplayTag, bool> CachedTagStates;
	
	// Tag事件句柄
	TMap<FGameplayTag, FDelegateHandle> TagEventHandles;

	void RegisterMonitoredTags(UAbilitySystemComponent* ASC);
	void UnregisterMonitoredTags(UAbilitySystemComponent* ASC);
	
	// Tag计数变化回调（NewCount为Tag的引用计数，>0表示存在）
	void OnMonitoredTagCountChanged(const FGameplayTag Tag, int32 NewCount);
	
public:

	virtual void UpdateOverlayPose(const float InDeltaSeconds);
	
	UFUNCTION(BlueprintCallable, Category = "Overlay")
	void SetOverlayPreviousLayerWeight(float Weight);
	
	UFUNCTION(BlueprintCallable, Category = "Overlay")
	void StartOverlayPreviousLayerWeight();

	UFUNCTION(BlueprintCallable, Category = "Overlay")
	void ClearOverlayPreviousLayerWeight();

#pragma endregion
	

#pragma region Ragdoll
public:
	FPoseSnapshot& SnapshotFinalRagdollPose();
	
	UPROPERTY(BlueprintReadOnly)
	FPoseSnapshot RagdollPose;

#pragma endregion

#pragma region Stride Warpping
	UPROPERTY(BlueprintReadOnly, Category = "StrideWarpping")
	float StrideScale;

	UPROPERTY(BlueprintReadOnly, Category = "StrideWarpping")
	FVector StrideDirection;

#pragma endregion

#pragma region Montage Interrupt
public:
	// 蒙太奇插槽打断配置数据资产 如果未配置，初始化时会自动从父类继承
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Montage Interrupt")
	TObjectPtr<UMontageSlotInterruptDataAsset> MontageInterruptDataAsset;
	
	void InitializeMontageInterruptDataAsset();
	
	UFUNCTION(BlueprintPure, Category = "Montage Interrupt")
	float GetEffectiveSlotWeight(FName InSlotName) const;

protected:
	virtual void StopAllMontagesByGroupName(FName InGroupName, const FMontageBlendSettings& BlendOutSettings, const UAnimMontage* NewMontage = nullptr) override;
	
#pragma endregion


#pragma region Locomotion 

protected:
	
	// Cache Sprint Total Time
	float MovingAccumulateTime;
	
	bool bAllowCaculateMovingTime;

	/*EMovementGait CacheMovementGaitMode;*/
	FGameplayTag CacheMovementGaitMode;

	void CaculateMovingAccumulateTime(float InDeltaTime);

	UPROPERTY()
	ELocomotionStatus LocomotionStatus;

public:
	
	void SetMovingAccumulateTime(float InTime);
	void SetAllowCaculateMovingTime(bool InValue);
	void SetMovementGaitMode(const FGameplayTag& InGaitMode);
	
	FORCEINLINE float GetMovingAccumulateTime() const { return MovingAccumulateTime; }
	FORCEINLINE FGameplayTag GetMovementGaitMode() const { return CacheMovementGaitMode; }

	void SetLocomotionStatus(ELocomotionStatus InStatus);
	
	UFUNCTION(BlueprintPure, Category = Animation)
	FORCEINLINE ELocomotionStatus GetLocomotionStatus() const { return LocomotionStatus; }

#pragma endregion

#pragma region Weapon

public:
	UPROPERTY()
	ELocomotionDataChangedType DataChangedType = ELocomotionDataChangedType::MAX;

#pragma endregion

#pragma region HelperFunction
	/**
		* 获取指定动画在特定时间的骨骼组件空间变换
		* @param Animation 想要采样的动画序列
		* @param Time 采样时间点
		* @param BoneName 骨骼名称 (例如 "hand_r")
		* @return 返回组件空间下的 Transform
		*/
	UFUNCTION(BlueprintCallable, Category = "Animation|Tools")
	FTransform GetBoneTransformFromAnim(const UAnimSequenceBase* Animation, float Time, FName BoneName);

	UFUNCTION(BlueprintCallable,BlueprintPure, Category = "Animation|Tools")
	UVMM_GameplayAbility_Locomotion* GetLocomotionAbility();

	UFUNCTION(BlueprintCallable,BlueprintPure, Category = "Animation|Tools")
	UAnimMontage* GetLocomotionMontage();

	

	UPROPERTY(Transient)
	TWeakObjectPtr<UVMM_GameplayAbility_Locomotion> CachedLocomotionAbility;
#pragma endregion

	UPROPERTY(BlueprintReadOnly, Category = "Slope")
	float AccelerationOffset = 0.f;
	
	UPROPERTY(EditAnywhere, Category = "Slope")
	FInputScaleBiasClamp SlopeClamp;
			
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slope")
	float CurrentSlopeAngle = 0.f;
						
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slope")
	float CurrentSlopeRatio = 0.f;
			
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slope")
	float SlopeRatioSmoothSpeed = 5.f;

	// Key: 速度/Value: 坡度衰减比例 （0 ~ 1）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slope")
	FRuntimeFloatCurve SlopeRatioCurve;

	UPROPERTY()
	EInputDirection AnimatedDirection = EInputDirection::Forward;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loocmotion")
	FPoseSnapshot LocomotionPose;
			
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loocmotion")
	float CurrentLocomotionPoseWeight = 0.f;
	static void PredictSnapshotPose(FPoseSnapshot& Snapshot, const USkeletalMeshComponent* SkeletalMeshComponent, const FRotator NewRootRotation);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stride Warping")
	FName StrideWarpingAlphaName = "StrideWarpingAlpha";
	
	UPROPERTY(BlueprintReadOnly, Category = "Stride Warping")
	float StrideWarpingAlpha;

	/** Return Stride Warping alpha */
	UFUNCTION(BlueprintPure, Category = "Stride Warping", meta = (NotBlueprintThreadSafe))
	virtual float GetStrideWarpingAlpha() const;

	/** Calculate view rotation */
	virtual void CalculateStrideWarping(const float InDeltaSeconds);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Foot IK")
	FName FootIKAlphaName = "FootIKAlpha";

	UPROPERTY(BlueprintReadOnly, Category = "Foot IK")
	bool bEnableFootPinning = false;
		
	UPROPERTY(BlueprintReadOnly, Category = "Foot IK")
	bool bEnableFootSlopeWarping = false;

	UPROPERTY(BlueprintReadOnly, Category = "Foot IK")
	bool bForceFootPinningReset = false;

	UPROPERTY(BlueprintReadOnly, Category = "Foot IK")
	float FootIKAlpha;

	/** Return FootIk alpha */
	UFUNCTION(BlueprintPure, Category = "Stride Warping", meta = (NotBlueprintThreadSafe))
	virtual float GetFootIKAlpha() const;

	void EvaluateFootIKState();
	virtual void CalculateFootIK(const float InDeltaSeconds);

	UPROPERTY(BlueprintReadOnly, Category = "Foot IK")
	FVector FloorNormal = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slope Offset")
	FName SlopeOffsetAlphaName = "SlopeOffsetAlpha";

	UPROPERTY(BlueprintReadOnly, Category = "Slope Offset")
	float SlopeOffsetAlpha;

	/** Return SlopeOffset alpha */
	UFUNCTION(BlueprintPure, Category = "Slope Offset", meta = (NotBlueprintThreadSafe))
	virtual float GetSlopeOffsetAlpha() const;

	/** Calculate view rotation */
	virtual void CalculateSlopeOffset(const float InDeltaSeconds);
	
};

// UCLASS()
// class UAnimNotifyState_UpdateAimOffsetWeight : public UAnimNotifyState
// {
// 	GENERATED_BODY()
// 	
// public:
// 	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp,
// 		UAnimSequenceBase* Animation,
// 		float TotalDuration,
// 		const FAnimNotifyEventReference& EventReference) override;
// 	virtual void NotifyEnd(USkeletalMeshComponent * MeshComp, UAnimSequenceBase * Animation, const FAnimNotifyEventReference& EventReference) override;
//
// };
