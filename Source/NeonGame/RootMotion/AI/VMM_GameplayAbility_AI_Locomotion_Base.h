#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "RootMotion/VMM_Types.h"
#include "Animation/AnimInstance.h"
#include "GameplayTagContainer.h"
#include "RootMotion/NeonMonster_AnimInstance.h"
#include "VMM_GameplayAbility_AI_Locomotion_Base.generated.h"

class UAnimMontage;
class UAbilitySystemComponent;
class UMovementComponent;
class UNeonAICharacterMovementComponent;
class ULyraAbilitySystemComponent;
struct FVirtualSkillParamsGroup;
class UVMM_LocomotionData;
struct FChooserFilterParameters;
class UVMM_AnimInstance;
/**
 * 独立的 AI Locomotion Ability 基类（保留网络播放支持的 helper）
 * 提供：AnimInstance/ASC/Movement 获取、Owner AnimInstance 的 LocomotionStatus 写入、
 * PlaySkillMontage wrapper（基于 ULyraAbilitySystemComponent::PlaySkillMontage）、及 Start/Loop/Stop/Jump 常用字段。
 *
 * 注意：montage 的缓存（哪一个 montage 属于哪个状态）不在 Base 中共享，
 * 各子类应在自己的类内维护 montage 指针与本地 LocalID。
 */
UCLASS(abstract, NotBlueprintable)
class NEONGAME_API UVMM_GameplayAbility_AI_Locomotion_Base : public ULyraGameplayAbility
{
	GENERATED_BODY()

public:
	UVMM_GameplayAbility_AI_Locomotion_Base(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:

	//~UGameplayAbility interface
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;


	/** Return whether the locomotion animation can be response */
	virtual bool CanResponseMovement() const;


#pragma region BaseFunc
	/** End current ability cleanly */
	void EndStateAbilitySuccessfully();

	void ClearMontageBindEvents();

	void EndStateAbilityFailed();


	/** Safe accessors */
	UFUNCTION(BlueprintPure,Category = "AI_Locomotion")
	UNeonMonster_AnimInstance* GetAnimInstanceFromActorInfo_Safe() const;
	UFUNCTION(BlueprintPure, Category = "AI_Locomotion")
	UAbilitySystemComponent* GetAbilitySystemComponentFromActorInfo_Safe() const;
	UFUNCTION(BlueprintPure, Category = "AI_Locomotion")
	UMovementComponent* GetMovementComponentFromActorInfo_Safe() const;
	UFUNCTION(BlueprintPure, Category = "AI_Locomotion")
	UNeonAICharacterMovementComponent* GetAICharacterMovementCompSafe() const;

	/** If AnimInstance is UVMM_AnimInstance, set its LocomotionStatus */
	void SetOwnerLocomotionStatus() const;

	ELocomotionStatus GetOwnerLocomotionStatus() const;

	/** 返回期望的输入旋转（用于 Start/Pivot 等决策），AI一般就是ControlRotation*/
	FRotator GetDesiredInputRotation() const;

	/** 返回期望的输入角度方向（可选输出旋转） */
	EAngleDirection GetDesiredInputDirection(FRotator* OutRotation = nullptr) const;

	/** Play montage via ULyraAbilitySystemComponent -> preserves network behavior */
	int32 PlaySkillMontage(const ELocomotionStatus Status, const FVirtualSkillParamsGroup& InSkillParamsGroup,
	                       UAnimMontage*& OutPlayMontage, float InPlayRate = 1.f, float InStartPosition = 0.f);
	/** Clear runtime montage bind event for given montage (safe) */
	void ClearMontageBindEvent(UAnimMontage* InMontage);

	/** Extracted Chooser helper copied from original Ability (用于 Start/Loop/Stop/Jump) */
	FChooserFilterParameters GetChooserFilterParameters(FChooserFootPositionSelection InFootPositionSelection) const;

#pragma endregion

#pragma region Callback

	virtual void OnMontageBlendOut(UAnimMontage* InMontage, bool bInterrupted);

	//下一帧触发 防止多播竞争
	UFUNCTION()
	virtual void OnMontageBlendOutTransition(UAnimMontage* InMontage, bool bInterrupted);
	/** Montage callback for subclasses (bound to AnimInstance delegates) */
	virtual void OnAnimSkillMontageBlendOutEvent(UAnimMontage* InMontage, bool bInterrupted, ELocomotionStatus InStaus);
	virtual void OnAnimSkillMontageBlendEndedEvent(UAnimMontage* InMontage, bool bInterrupted);

	UFUNCTION()
	virtual void OnMontageStartedCallback(UAnimMontage* MontageToPlay);
	UFUNCTION()
	virtual void OnMontageBlendingOutStarted(UAnimMontage* InMontage, bool bInterrupted);

#pragma endregion

#pragma region LocomotionMontage
public:
	/** 设置当前能力的 Locomotion montage 与本地 ID（蒙太奇可能为 nullptr） */
	void SetLocomotionMontage(UAnimMontage* InMontage, int32 InLocalID);

	/** 获取当前缓存的 Locomotion montage 对（返回副本） */
	TPair<TObjectPtr<UAnimMontage>, int32> GetAbilityLocomotionMontagePair() const;

	/** 快捷访问：取得缓存的蒙太奇资源（若无则返回 nullptr） */
	UFUNCTION(BlueprintPure, Category = "AI_Locomotion")
	UAnimMontage* GetLastLocomotionMontage() const;

	/** 快捷访问：取得缓存的蒙太奇资源（若无则返回 nullptr） */
	UFUNCTION(BlueprintPure, Category = "AI_Locomotion")
	UAnimMontage* GetAbilityLocomotionMontage() const;

	/** 快捷访问：取得缓存的本地网络 ID（若无返回 INDEX_NONE） */
	UFUNCTION(BlueprintPure, Category = "AI_Locomotion")
	int32 GetAbilityLocomotionMontageNetworkID() const;
#pragma endregion

protected:
	/** Cached delegates */
	FOnMontageBlendingOutStarted MontageBlendOutDelegate;
	FOnMontageEnded MontageBlendEndedDelegate;

	/** Cached ActivateDataAsset similar to original (optional) */
	UPROPERTY(Transient)
	TObjectPtr<const class UVMM_LocomotionData> ActivateDataAsset;

	/** Flag used by montage callbacks */
	bool bIsBlendingOut = false;

	// --- Fields migrated from original AILocomotion required by Start logic ---
public:
	UPROPERTY(Transient)
	int32 IgnoreStartTagCount = 0;

	UPROPERTY(Transient)
	int32 StartFootIndex = 0;

	UPROPERTY(Transient)
	double StartMontageTime = 0.f;

	//默认的LocomotionStaus，理论上一开始创立后，不可改变
	ELocomotionStatus LocomotionStatus;

protected:
	//在can activate的时候判断是否生效并修改，之后复用
	//mutable const FLocomotionParams* theLocomotionParams;
	//mutable FChooserFilterParameters ChooserFilterParams;
	FRotator TargetStartRotation;
	EAngleDirection StartMontageDirection = EAngleDirection::MAX;
	EInputDirection ActivatedInputDirection = EInputDirection::MAX;
	FVirtualSkillParamsGroup StartSkillParamsGroup;

private:
	///** 共享数据还是应该放到anim instance中 */
	//TPair<TObjectPtr<UAnimMontage>, int32> LocomotionMontagePair = { nullptr, INDEX_NONE };
};