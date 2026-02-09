#pragma once

#include "CoreMinimal.h"
#include "NeonAIConditionTypes.h"
#include "WorldConditionBase.h"
#include "WorldConditionContext.h"
#include "WorldConditionTypes.h"
#include "NeonAIFaceToCondition.generated.h"

USTRUCT(BlueprintType)
struct FNeonAIFaceToCheckData
{
	GENERATED_BODY()

	/** The minimum angle (degrees) this animation is suitable for. Positive for right turn, negative for left. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MinAngle = 0.f;

	/** The maximum angle (degrees) this animation is suitable for. Positive for right turn, negative for left. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxAngle = 0.f;

	void Init()
	{
		if (MinAngle > MaxAngle)
		{
			float temp = MinAngle;
			MinAngle = MaxAngle;
			MaxAngle = temp;
		}
	}
};

USTRUCT(BlueprintType, DisplayName = "IsFaceTo")
struct FNeonAIFaceToCondition : public FWorldConditionBase
{
	GENERATED_BODY()

	FNeonAIFaceToCondition() = default;

	explicit FNeonAIFaceToCondition(const FNeonAIFaceToCheckData& CheckData) : Query(CheckData) {}

	virtual TObjectPtr<const UStruct>* GetRuntimeStateType() const override { return nullptr; }

#if WITH_EDITOR
	/** @return Description to be shown in the UI. */
	virtual FText GetDescription() const override;
#endif

	virtual bool Initialize(const UWorldConditionSchema& Schema) override
	{
		if (const UNeonAIConditionSchema* ConditionSchema = Cast<UNeonAIConditionSchema>(&Schema))
		{
			bCanCacheResult = false;
			TargetDataRef = ConditionSchema->GetTargetDataRef();
			AITransformDataRef = ConditionSchema->GetAITransformDataRef();
			return true;
		}
		return false;
	}

	virtual bool Activate(const FWorldConditionContext& Context) const override
	{
		return true;
	}

	virtual FWorldConditionResult IsTrue(const FWorldConditionContext& Context) const override;

private:
	FWorldConditionContextDataRef TargetDataRef;

	FWorldConditionContextDataRef AITransformDataRef;
	
	UPROPERTY(EditAnywhere, Category = "Default")
	FNeonAIFaceToCheckData Query;
};
