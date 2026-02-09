#pragma once

#include "AI/StateTree/NeonAIStateTreeNodes.h"
#include "Conditions/StateTreeCommonConditions.h"
#include "NeonAIStateTreeCondition_EnumHasFlag.generated.h"

USTRUCT(DisplayName = "Enum Has Flag")
struct FNeonAIStateTreeCondition_EnumHasFlag : public FNeonAIStateTreeConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FStateTreeCompareEnumConditionInstanceData;

	FNeonAIStateTreeCondition_EnumHasFlag() = default;

	explicit FNeonAIStateTreeCondition_EnumHasFlag(const EStateTreeCompare InInverts)
		: bInvert(InInverts == EStateTreeCompare::Invert)
	{}

	FNeonAIStateTreeCondition_EnumHasFlag(const bool bInInverts)
		: bInvert(bInInverts)
	{}

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
	virtual void OnBindingChanged(const FGuid& ID, FStateTreeDataView InstanceData, const FPropertyBindingPath& SourcePath, const FPropertyBindingPath& TargetPath, const IStateTreeBindingLookup& BindingLookup) override;
#endif

	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bInvert = false;
};
