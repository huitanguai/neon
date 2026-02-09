// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense.h"
#include "Perception/AISenseConfig.h"
#include "NeonAISense_SyncPerception.generated.h"

class UNeonAISense_SyncPerception;

USTRUCT(BlueprintType)
struct FNeonAISyncPerceptionEvent
{
	GENERATED_BODY()
	
	typedef class UNeonAISense_SyncPerception FSenseClass;
	
	/** 触发事件的控器器 */
	UPROPERTY(BlueprintReadWrite, Category = "AI|Perception")
	TWeakObjectPtr<AActor> OwnerController;
	
	/** 目标的Actor */
	UPROPERTY(BlueprintReadWrite, Category = "AI|Perception")
	TWeakObjectPtr<AActor> Target;

	/** Updated stimulus */
	UPROPERTY(BlueprintReadWrite, Category = "AI|Perception")
	FAIStimulus Stimulus;
};

/**
 * 
 */
UCLASS(DisplayName = "AI Sync Perception Config")
class NEONGAME_API UNeonAISenseConfig_SyncPerception : public UAISenseConfig
{
	GENERATED_BODY()
	
public:
	UNeonAISenseConfig_SyncPerception();
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sense", NoClear, config)
	TSubclassOf<UNeonAISense_SyncPerception> Implementation;

	virtual TSubclassOf<UAISense> GetSenseImplementation() const override;
};

/**
 * 
 */
UCLASS(DisplayName = "AISense_SyncPerception")
class NEONGAME_API UNeonAISense_SyncPerception : public UAISense
{
	GENERATED_BODY()
	
	UPROPERTY()
	TArray<FNeonAISyncPerceptionEvent> RegisteredEvents;

public:
	UNeonAISense_SyncPerception(const FObjectInitializer& ObjectInitializer);
	
	void RegisterEvent(const FNeonAISyncPerceptionEvent& Event);	

	UFUNCTION(BlueprintCallable, Category = "AI|Perception")
	static void ReportSyncPerceptionEvent(UObject* WorldContextObject, const FNeonAISyncPerceptionEvent& Event);

protected:
	virtual float Update() override;
};
