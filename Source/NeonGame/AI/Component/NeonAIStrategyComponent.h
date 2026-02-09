#pragma once

// 策略组件，后续决策部分逻辑放入此处

#include "Components/ActorComponent.h"

#include "BehaviorTree/BehaviorTreeTypes.h"

#include "AI/NeonAICommon.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "NeonAIStrategyComponent.generated.h"


UCLASS(ClassGroup=AI, meta = (BlueprintSpawnableComponent), hidecategories = (Sockets, Collision, Activation), Config=NeonAI)
class UNeonAIStrategyComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UNeonAIStrategyComponent();
protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	virtual void UninitializeComponent() override;
	virtual void OnRegister() override;
public:
    // 策略组件初始化
	void Init();

	void InitBlackboard();
	
	void ClearBlackboard();

protected:
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "StrategyConfig", meta=(ClampMin=0.1, ClampMax=10))
	float StrategyInterval = 0.5f;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	FName StrategyKeyName = "Strategy";

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	FName EnemyTargetKeyName = "TargetActor";
	
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	FName EnemyTargetLocationKeyName = "TargetLoc";
private:
	UPROPERTY(Transient)
	TObjectPtr<class AAIController> NeonAIController;

	UPROPERTY(Transient)
	TObjectPtr<class UBlackboardComponent> BBComponent;

	struct FBlackboard::FKey StrategyKey;

	struct FBlackboard::FKey EnemyTargetLocationKey;

	struct FBlackboard::FKey EnemyTargetKey;
};