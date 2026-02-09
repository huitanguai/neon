#pragma once

#include "AI/Data/NeonAIDifficultyConfigDataTable.h"
#include "AI/Delivery/NeonAIDeliverySettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonAIInvasionSubsystem.generated.h"

UCLASS()
class UNeonAIInvasionSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	void ResumeInvasionEventCooldown();
	UFUNCTION(BlueprintCallable)
	void PauseInvasionEventCooldown();

protected:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	virtual TStatId GetStatId() const override;
	virtual void Tick(float DeltaTime) override;

protected:
	void UpdateInvasionEvent(float DeltaTime);

	bool CanTriggerInvasionEvent() const;
	
	void TryTriggerInvasionEvent();

	bool ActorHasQualificationToTriggerInvasionEvent(const AActor* Candidate, const ACharacter* PlayerCharacter, bool& bShouldExclude) const;

	bool TriggerInvasionEventByChosenActor(const AActor* Candidate, const AActor* Instigator);
	
	UFUNCTION(BlueprintCallable, Category="NeonAI|Event")
	bool ManuallyTriggerInvasionEvent(FNeonAIInvasionEventData& EventData);
	
	bool TriggerInvasionEvent_Internal(FNeonAIInvasionEventData& EventData, bool bForceTrigger = false);

public:
	void OnChosenActorTriggerInvasionEventEnd(bool bSuccess, FName EndReason, FNeonAIInvasionEventData* InvasionEventData = nullptr);
	
	int32 GetChosenActorMaxTryTriggerInvasionEventTimes() const;

	UFUNCTION(BlueprintCallable, Category="NeonAI|Event")
	bool IsInInvasionEvent() const { return bInvasionEventActivate; }

	UFUNCTION(BlueprintCallable, Category="NeonAI|Event")
	bool IsTryingTriggerInvasionEvent() const { return ChosenTriggerInvasionEventActor.IsValid(); }

	UFUNCTION(BlueprintCallable)
	void OnInvasionEventBegin(const FNeonAIInvasionEventData& EventData);
	
	UFUNCTION(BlueprintCallable)
	void OnInvasionEventEnd(const FNeonAIInvasionEventData& EventData);

	UFUNCTION(BlueprintCallable)
	const FNeonAIInvasionEventConfig& GetInvasionEventConfig() const { return InvasionEventConfig; }

protected:
	TMap<ENeonAIInvasionEventType, FNeonAIDifficultyConfig_Invasion> CachedInvasionDifficultyConfigMap;
	
private:
	// 入侵事件Tick频率
	float TryTriggerInvasionEventTickInterval = 1.f;
	float NextTryTriggerInvasionEventTime = 1.f;

	uint8 bInvasionEventActivate : 1 = false;
	uint8 bLastInvasionEventTriggerFailed : 1 = false;
	float LastInvasionEventTriggerTime = -1.f;
	int32 RemainTryTriggerInvasionEventTimes = 0;
	
	UPROPERTY(Transient)
	TWeakObjectPtr<const AActor> ChosenTriggerInvasionEventActor;
	UPROPERTY(Transient)
	TWeakObjectPtr<const AActor> ChosenTriggerInvasionEventInstigator;
	
	mutable FNeonAIInvasionEventConfig InvasionEventConfig;
	mutable double LastInvasionEventTimeStamp = -1.f;
	mutable double LastTryTriggerInvasionEventTimeStamp = -1.f;
	
	// 最近一次暂停入侵事件的时间戳
	double LastInvasionCooldownPausedTime = -1.f;
	double LastInvasionCooldownResumeTime = -1.f;
};
