#pragma once

#include "WorldConditionBase.h"
#include "WorldConditionContext.h"
#include "AI/NeonAICommon.h"
#include "AI/Condition/NeonAIConditionTypes.h"
#include "Animation/AnimMontage.h"
#include "NeonAIInjuredCondition.generated.h"

class UNeonAIInjuredConditionSchema;

UENUM(BlueprintType)
enum class ENeonAILimbInjuredFlagOperator : uint8
{
	And,
	Or,
	NotAll,
	NotOr,
	NumGreater,
	InSelectedFlags_NumGreater0,
	InSelectedFlags_NumGreater1,
	InSelectedFlags_NumGreater2,
	InSelectedFlags_NumGreater3,
};

USTRUCT(BlueprintType)
struct FNeonAILimbInjuredCheckData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Meta = (Bitmask, BitmaskEnum = "/Script/NeonGame.ENeonAILimbInjuredFlags"))
	uint8 CheckInjuredFlags = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonAILimbInjuredFlagOperator CheckOperator = ENeonAILimbInjuredFlagOperator::And;
};

UCLASS()
class UNeonAIInjuredConditionSchema: public UWorldConditionSchema
{
	GENERATED_BODY()
public:
	explicit UNeonAIInjuredConditionSchema(const FObjectInitializer& InObjectInitializer) :
		Super(InObjectInitializer)
	{
		InjuredDataRef = AddContextDataDesc(TEXT("InjuredData"), FNeonAIConditionInjuredData::StaticStruct(), EWorldConditionContextDataType::Dynamic);
	}

	virtual bool IsStructAllowed(const UScriptStruct* InScriptStruct) const override
	{
		return InScriptStruct && InScriptStruct->GetName().Contains(TEXT("Injured"));
	}

	FWorldConditionContextDataRef GetInjuredDataRef() const { return InjuredDataRef; }
private:
	FWorldConditionContextDataRef InjuredDataRef;
};

USTRUCT(BlueprintType, DisplayName = "IsInjured")
struct FNeonAIInjuredCondition : public FWorldConditionBase
{
	GENERATED_BODY()

	FNeonAIInjuredCondition() = default;

	explicit FNeonAIInjuredCondition(const FNeonAILimbInjuredCheckData CheckData) : Query(CheckData) {}

	virtual TObjectPtr<const UStruct>* GetRuntimeStateType() const override { return nullptr; }

#if WITH_EDITOR
	/** @return Description to be shown in the UI. */
	virtual FText GetDescription() const override;
#endif

	virtual bool Initialize(const UWorldConditionSchema& Schema) override
	{
		if (const UNeonAIInjuredConditionSchema* InjuredSchema = Cast<UNeonAIInjuredConditionSchema>(&Schema))
		{
			bCanCacheResult = false;
			InjuredDataRef = InjuredSchema->GetInjuredDataRef();
			return true;
		}
		if (const UNeonAIConditionSchema* ConditionSchema = Cast<UNeonAIConditionSchema>(&Schema))
		{
			bCanCacheResult = false;
			InjuredDataRef = ConditionSchema->GetInjuredDataRef();
			return true;
		}

		return false;
	}

	virtual bool Activate(const FWorldConditionContext& Context) const override
	{
		return true;
	}

	virtual FWorldConditionResult IsTrue(const FWorldConditionContext& Context) const override
	{
		FWorldConditionResult Result(EWorldConditionResultValue::IsFalse, bCanCacheResult);
		if (const FNeonAIConditionInjuredData* InjuredData = Context.GetContextDataPtr<FNeonAIConditionInjuredData>(InjuredDataRef))
		{
			if (IsInjured(InjuredData->InjuredFlags, Query))
			{
				Result.Value = EWorldConditionResultValue::IsTrue;
			}
		}
		return Result;
	}

	static bool IsInjured(const ENeonAILimbInjuredFlags InjuredFlags, const FNeonAILimbInjuredCheckData& CheckData);

private:

	FWorldConditionContextDataRef InjuredDataRef;

	UPROPERTY(EditAnywhere, Category = "Default")
	FNeonAILimbInjuredCheckData Query;

	UPROPERTY(EditAnywhere, Category = "Default")
	FString ConditionDescription;
};

USTRUCT(BlueprintType, meta=(ShowOnlyInnerProperties))
struct FNeonAIInjuredConditionQueryDefinition
{
	GENERATED_BODY()

	FNeonAIInjuredConditionQueryDefinition()
	{
		Condition.SetSchemaClass(UNeonAIInjuredConditionSchema::StaticClass());
	}

	UPROPERTY(EditAnywhere)
	FWorldConditionQueryDefinition Condition;

	// UPROPERTY(EditAnywhere)
	// FString Description;
};

USTRUCT(BlueprintType, meta=(ShowOnlyInnerProperties))
struct FNeonAILimbInjuredAnimStateCalcConfig
{
	GENERATED_BODY()

	// TODO：HD2怪物使用配置，后续移除
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENeonAILimbInjuredAnimState TargetState = ENeonAILimbInjuredAnimState::Default;

	// RootMotion 受伤动画状态标签
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FNeonAIAnimLogicState TargetAnimState;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float Priority = 1.f;

	UPROPERTY(EditAnywhere)
	FNeonAIInjuredConditionQueryDefinition QueryDefinition;
};

USTRUCT(BlueprintType)
struct FNeonAILimbInjuredAnimMontageConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> Montage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FNeonAIInjuredConditionQueryDefinition Condition;
};