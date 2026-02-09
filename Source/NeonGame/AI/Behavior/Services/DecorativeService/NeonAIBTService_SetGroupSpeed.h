// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AI/Services/NeonBTService.h"
#include "GameplayTagContainer.h"
#include "NeonAIBTService_SetGroupSpeed.generated.h"

// Forward declarations
class UDataTable;
class ANeonAICharacter;

/** 节点内存：保存原始速度状态 */
struct FNeonAIBTService_SetGroupSpeedMemory
{
	FNeonAIBTService_SetGroupSpeedMemory() { Reset(); }

	float SavedSpeedScale;

	void Reset()
	{
		SavedSpeedScale = 1.0f;
	}
};

/** 速度查询方式 */
UENUM(BlueprintType)
enum class ENeonAISpeedQueryType : uint8
{
	UseAbsoluteSpeed UMETA(DisplayName = "绝对速度(cm/s)"),
	UseCustomScale UMETA(DisplayName = "速度倍率"),
	ByRace UMETA(DisplayName = "按种族(TODO)"),
	ByAITag UMETA(DisplayName = "按AI标签(TODO)")
};

/**
 * AI群体速度设置Service
 * 支持按种族/标签查询、自定义倍率、绝对速度值设置
 */
UCLASS(DisplayName="SetGroupSpeed", Category="NeonAI", HideCategories=(Advanced, Service))
class NEONGAME_API UNeonAIBTService_SetGroupSpeed : public UNeonBTService
{
	GENERATED_BODY()

public:
	UNeonAIBTService_SetGroupSpeed();

	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void OnCeaseRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	virtual uint16 GetInstanceMemorySize() const override;
	virtual void InitializeMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryInit::Type InitType) const override;
	virtual void CleanupMemory(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTMemoryClear::Type CleanupType) const override;

protected:
	UPROPERTY(EditAnywhere, Category = Node, DisplayName = "速度设置方式")
	ENeonAISpeedQueryType QueryType = ENeonAISpeedQueryType::UseAbsoluteSpeed;

	/** 目标绝对速度，UE单位为cm/s（500 cm/s = 5 m/s） */
	UPROPERTY(EditAnywhere, Category = Node, DisplayName = "目标绝对速度(cm/s)",
		meta = (EditCondition = "QueryType == ENeonAISpeedQueryType::UseAbsoluteSpeed", EditConditionHides, ClampMin = "1.0", ClampMax = "5000.0"))
	float TargetAbsoluteSpeed = 500.0f;
 
	UPROPERTY(EditAnywhere, Category = Node, DisplayName = "速度倍率",
		meta = (EditCondition = "QueryType == ENeonAISpeedQueryType::UseCustomScale", EditConditionHides, ClampMin = "0.1", ClampMax = "10.0"))
	float CustomSpeedScale = 1.0f;

	UPROPERTY(EditAnywhere, Category = Node, DisplayName = "退出时恢复原速度")
	uint8 bResetOnCease : 1;

private:
	float QuerySpeedScaleFromDataTable(const ANeonAICharacter* AICharacter) const;
};
