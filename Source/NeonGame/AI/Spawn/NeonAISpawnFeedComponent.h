// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NeonAISpawnFeedComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonAISpawnFeed_KeepFeedingChangeEvent, AActor*, OwningActor, bool, bNowKeepFeeding);

/*刷怪的喂养组件，可以处理饥饿或者吃饱状态*/
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonAISpawnFeedComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Meta = (ClampMin = "0", UIMin = "0"))
	float KeepFeedingCapacity = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Meta = (ClampMin = "0", UIMin = "0"))
	bool bUseIntervalCheck = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Meta = (ClampMin = "0", UIMin = "0"), meta = (EditCondition = bUseIntervalCheck, EditConditionHides))
	float UpdateFeedingCapacityInterval = 2;

public:

	UPROPERTY(BlueprintAssignable)
	FNeonAISpawnFeed_KeepFeedingChangeEvent	OnKeepFeedingChangeEvent;

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Spawn", Replicated, ReplicatedUsing = OnRep_RepNotifyKeepFeedingChange)
	bool bIsKeepFeeding;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Spawn")
	float FeedingCapacity;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "Spawn")
	double UpdateFeedingCapacity;

public:	
	// Sets default values for this component's properties
	UNeonAISpawnFeedComponent();


protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	virtual void SetKeepFeeding(bool bIsKeepFeedingNew);

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void DoUpdateFeedingCapacity();
protected:
	UFUNCTION()
	virtual void OnRep_RepNotifyKeepFeedingChange();


#if WITH_EDITOR

public:
	virtual void CheckAssets(bool IsPostLoad = false);

	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

#endif //WITH_EDITOR
};
