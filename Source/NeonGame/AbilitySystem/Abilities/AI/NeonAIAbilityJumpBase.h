#pragma once
#include "CoreMinimal.h"
#include "NeonAIAbilityBase.h"
#include "NeonAIAbilityMontageBase.h"
#include "Components/SkinnedMeshComponent.h"
#include "NeonAIAbilityJumpBase.generated.h"

class UNeonAbilityTask_PlayMontageWaitForEvent;
/**
 * @brief AI跳跃能力基类
 * @note 该类用于实现AI的跳跃能力，使用LaunchCharacter实现
 */
UCLASS()
class UNeonAIAbilityJumpBase : public UNeonAIAbilityMontageBase
{
	GENERATED_BODY()

public:
	UNeonAIAbilityJumpBase();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	void OnMotionWarpingFlyingEnd(const FGameplayAbilityActorInfo* ActorInfo);

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	
	FVector CalculateJumpTargetLocation(bool IsNeedPreDict = true) const;

	float CalculateLaunchVelocityAndTime(const FVector& TargetLocation, FVector& OutVelocity) const;





protected:
	virtual void OnAnimMontageTaskReceivedEvent(FGameplayTag EventTag, FGameplayEventData EventData);


	virtual void OnReceivedAttackHitEvent(FGameplayTag EventTag, FGameplayEventData EventData) override;

	virtual bool OnTick(float DeltaTime);

	//virtual void OnAnimMontageTaskNotifyBegin(FName NotifyName);

	//virtual void OnAnimMontageTaskNotifyEnd(FName NotifyName);
protected:

	/** Whether to validate predicted location against navmesh */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump")
	bool bCheckPositionNavigable;
	//
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jump",meta = (EditCondition = "bCheckPositionNavigable"))
	float CheckPositionNavigable_LandDiff = 1000;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|MotionWarping")
	bool  bIsEnableMotionWarping = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|MotionWarping")
	FName  MotionWarpingTargetName = TEXT("JumpTarget");

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Jump|MotionWarping")
	FGameplayTag  TriggerTrackEventTag = FGameplayTag::RequestGameplayTag(TEXT("Ability.Montage.Trigger"));
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|MotionWarping")
	FGameplayTag  MotionWarpingNotifytBeginTag = FGameplayTag::RequestGameplayTag(TEXT("AnimTag.Ability.DynamicPlayRateBegin"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|MotionWarping")
	FGameplayTag  MotionWarpingNotifytEndTag = FGameplayTag::RequestGameplayTag(TEXT("AnimTag.Ability.DynamicPlayRateEnd"));

	//跳跃之后，在这个时间之内，会进行加权平均的方向和落点判断。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|MotionWarping")
	float JumpCalcDirTimeAfterJump = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|MotionWarping")
	float JumpLandRange = 200.f;

	////玩家跑出一定范围，同向检查的范围，如果反向，就不追踪
	//UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|MotionWarping")
	//float JumpLandDirectionTrackRange = 500.f;

	//玩家在起点附近的距离
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|MotionWarping")
	float JumpLandFollowRange = 150.f;
	//会取notifyState的长度
	//UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|MotionWarping")
	float MotionWarpingTime = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|MotionWarping")
	float MotionWarpiongHorizontalSpeed = 2000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Jump|MotionWarping")
	FRuntimeFloatCurve MotionWarpiongHorizontalSpeedCurve;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump", meta=(ClampMin=0.f, ClampMax=5000.f, UIMin=0.f, UIMax=5000.f))
	float MaxHorizontalJumpDistance = 3000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump", meta=(ClampMin=1.f, ClampMax=3000.f, UIMin=1.f, UIMax=2000.f))
	float JumpHorizontalSpeed = 1500.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump", meta=(ClampMin=0.f, ClampMax=3000.f, UIMin=0.f, UIMax=2000.f))
	float MaxJumpHeight = 2000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump", meta=(ClampMin=0.f, ClampMax=5000.f, UIMin=0f, UIMax=300.f))
	float JumpAcceptRadius = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump", meta=(ClampMin=0.f, ClampMax=1000.f, UIMin=0f, UIMax=100.f))
	float JumpAcceptRadiusDeviation = 20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump", meta=(ClampMin=0.f, ClampMax=30.f, UIMin=0f, UIMax=30.f))
	float JumpDirectionRandomDeviationAngle = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump", meta=(ClampMin=0.1f, ClampMax=5.f, UIMin=0.1f, UIMax=5.f))
	float CustomGravityScale = 1.7f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump", meta=(ClampMin=0.5f, ClampMax=2.f, UIMin=1.5f, UIMax=2.f))
	float MontageTimeExtensionFactor = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	TEnumAsByte<ECollisionChannel> JumpTraceChannel = ECollisionChannel::ECC_WorldStatic;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	uint8 bFocusTargetInAir : 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	uint8 bPredictTarget : 1;

	// 是否在检查目标在导航网格上
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Jump")
	uint8 bCheckJumpTargetOnNavMesh : 1 = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Damage", meta=(EditCondition = "bEnableJumpDamage", EditConditionHides))
	TSubclassOf<UGameplayEffect> GameplayEffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Damage")
	uint8 bEnableJumpDamage : 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Debug")
	uint8 bDrawDebugInfo : 1;



protected:

private:

	float CachedGravityScale = -1.f;
	float CachedFlySpeed = -1.f;

	TWeakObjectPtr<AActor> CachedFocusTarget = nullptr;

	FVector CachedFocusLocation = FVector::ZeroVector;

	FVector JumpTargetLocation;

	uint8	bCachedFocusTargetIsActor : 1;

	FVector TargetActorLocationOnStart;

	FVector FinalPredictVelocity;

	float MotionMathingFlyTime;

	float DynamicPlayRate;

	float FollowBeginTime;

};
