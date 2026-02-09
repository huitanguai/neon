#pragma once

#include "WorldConditionBase.h"
#include "WorldConditionQuery.h"
#include "WorldConditionSchema.h"
#include "AI/NeonAICommon.h"
#include "NeonAIConditionTypes.generated.h"

USTRUCT()
struct FNeonAIConditionInjuredData
{
	GENERATED_BODY()

	FNeonAIConditionInjuredData() = default;

	explicit FNeonAIConditionInjuredData(const ENeonAILimbInjuredFlags InFlags) : InjuredFlags(InFlags)	{}
	
	ENeonAILimbInjuredFlags InjuredFlags;
};


USTRUCT(BlueprintType)
struct FNeonAIConditionTargetData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TWeakObjectPtr<const AActor> TargetActor = nullptr;

	UPROPERTY(EditAnywhere)
	FVector TargetLocation = FAISystem::InvalidLocation;

	UPROPERTY(EditAnywhere)
	FRotator TargetRotation = FAISystem::InvalidRotation;

	UPROPERTY(EditAnywhere)
	uint8 bPassTargetCheck : 1 = false;
};

USTRUCT()
struct FNeonAIConditionAITransformData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FVector AILocation = FAISystem::InvalidLocation;

	UPROPERTY(EditAnywhere)
	FRotator AIRotation = FAISystem::InvalidRotation;
};

UCLASS()
class UNeonAIConditionSchema : public UWorldConditionSchema
{
	GENERATED_BODY()

public:
	explicit UNeonAIConditionSchema(const FObjectInitializer& InObjectInitializer) :
		Super(InObjectInitializer)
	{
		InjuredDataRef = AddContextDataDesc(TEXT("InjuredData"), FNeonAIConditionInjuredData::StaticStruct(), EWorldConditionContextDataType::Dynamic);
		TargetDataRef = AddContextDataDesc(TEXT("TargetData"), FNeonAIConditionTargetData::StaticStruct(), EWorldConditionContextDataType::Dynamic);
		AITransformDataRef = AddContextDataDesc(TEXT("AITransformData"), FNeonAIConditionAITransformData::StaticStruct(), EWorldConditionContextDataType::Dynamic);
	}

	virtual bool IsStructAllowed(const UScriptStruct* InScriptStruct) const override
	{
		return InScriptStruct && InScriptStruct->IsChildOf(TBaseStructure<FWorldConditionBase>::Get())
			&& InScriptStruct->GetName().Contains(TEXT("NeonAI"));
	}
	FWorldConditionContextDataRef GetInjuredDataRef() const { return InjuredDataRef; }
	FWorldConditionContextDataRef GetTargetDataRef() const { return TargetDataRef; }
	FWorldConditionContextDataRef GetAITransformDataRef() const { return AITransformDataRef; }
private:
	FWorldConditionContextDataRef InjuredDataRef;
	FWorldConditionContextDataRef TargetDataRef;
	FWorldConditionContextDataRef AITransformDataRef;
};

USTRUCT(BlueprintType, meta=(ShowOnlyInnerProperties))
struct FNeonAIConditionQueryDefinition
{
	GENERATED_BODY()

	FNeonAIConditionQueryDefinition()
	{
		Condition.SetSchemaClass(UNeonAIConditionSchema::StaticClass());
	}
	
	UPROPERTY(EditAnywhere, DisplayName="ConditionQuery")
	FWorldConditionQueryDefinition Condition;
};

// 带有条件信息的蒙太奇配置
USTRUCT(BlueprintType)
struct FNeonAIConditionMontageConfig
{
	GENERATED_BODY()

	FNeonAIConditionMontageConfig()
	{
		Condition.SetSchemaClass(UNeonAIConditionSchema::StaticClass());
	}

	// 要播放的蒙太奇资源
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UAnimMontage> Montage = nullptr;

	// 播放条件
	UPROPERTY(EditAnywhere, DisplayName="ConditionDefinition")
	FWorldConditionQueryDefinition Condition;
};

