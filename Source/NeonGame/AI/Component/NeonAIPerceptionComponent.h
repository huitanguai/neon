#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ActorPooling/NeonActorPoolInterface.h"
#include "Perception/AIPerceptionComponent.h"
#include "NeonAIPerceptionComponent.generated.h"

class ANeonAIController;
class UNeonAIPerceptionConfigDataAsset;

UCLASS(ClassGroup=NeonAI, HideCategories=(Activation, Collision), meta=(BlueprintSpawnableComponent))
class UNeonAIPerceptionComponent : public UAIPerceptionComponent, public INeonObjectPoolInterface
{
	GENERATED_BODY()

	virtual void OnRegister() override;

	virtual void OnUnregister() override;
	
public:
	virtual void RegisterStimulus(AActor* Source, const FAIStimulus& Stimulus) override;

	void OnCachedPerceptionBeAffected(AActor* Source, const TSet<FAISenseID>& SenseIDs);

	bool IsPerceptionStimulusAffected(AActor* Source, const FAIStimulus& Stimulus, FGameplayTag& ModifyTag) const;

	void SetPerceptionConfig(UNeonAIPerceptionConfigDataAsset* InPerceptionConfig);

	UFUNCTION(BlueprintCallable)
	bool HasSkyEye() const { return bUseSkyEye; }
	
	UFUNCTION(BlueprintCallable)
	bool IsTargetLocationInSkyEyeRange(const FVector& TargetLocation) const;

protected:
	// INeonObjectPoolInterface begin
	virtual void PrepareForGame(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
	virtual void PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
	// INeonObjectPoolInterface end

	UFUNCTION()
	void OnBehaviorStateChanged(ANeonAIController* AIController, FGameplayTag LastBehavior, FGameplayTag NewBehavior);

	void ApplyPerceptionConfig(const FGameplayTag& BehaviorTag);

	/** 将当前缓存中已移除感知类型的刺激标记为过期，避免旧数据继续生效 */
	void ExpireRemovedSenses(const TSet<FAISenseID>& RemovedSenseIDs);

private:
	UPROPERTY(Transient)
	TObjectPtr<UNeonAIPerceptionConfigDataAsset> PerceptionConfig;

	UPROPERTY(Transient)
	TObjectPtr<ANeonAIController> NeonAIController;

	/** 最近一次应用配置的感知类型集合，用于检测行为切换时移除的感知通道 */
	TSet<FAISenseID> AppliedSenseIDs;
	
	UPROPERTY(Transient)
	uint8 bUseSkyEye : 1 = false;

	UPROPERTY(Transient)
	uint8 bSkyEyeRangeConsiderZ : 1 = false;

	UPROPERTY(Transient)
	float SkyEyeRange = 5000.f;
};
