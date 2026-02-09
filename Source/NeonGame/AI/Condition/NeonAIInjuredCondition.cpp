#include "AI/Condition/NeonAIInjuredCondition.h"

#include "IMediaTextureSample.h"

#if WITH_EDITOR
FText FNeonAIInjuredCondition::GetDescription() const
{
	// 更详细的表现？
	return FText::FromString("IsInjured");
}
#endif

bool FNeonAIInjuredCondition::IsInjured(const ENeonAILimbInjuredFlags InjuredFlags,
                                        const FNeonAILimbInjuredCheckData& CheckData)
{
	ENeonAILimbInjuredFlags CachedCheckFlags = static_cast<ENeonAILimbInjuredFlags>(CheckData.CheckInjuredFlags);
	if (CheckData.CheckOperator == ENeonAILimbInjuredFlagOperator::And)
	{
		if (EnumHasAllFlags(InjuredFlags, CachedCheckFlags))
		{
			return true;
		}
	}
	else if (CheckData.CheckOperator == ENeonAILimbInjuredFlagOperator::Or)
	{
		if (EnumHasAnyFlags(InjuredFlags, CachedCheckFlags))
		{
			return true;
		}
	}
	else if (CheckData.CheckOperator == ENeonAILimbInjuredFlagOperator::NotAll)
	{
		if (!EnumHasAllFlags(InjuredFlags, CachedCheckFlags))
		{
			return true;
		}
	}
	else if (CheckData.CheckOperator == ENeonAILimbInjuredFlagOperator::NotOr)
	{
		if (!EnumHasAnyFlags(InjuredFlags, CachedCheckFlags))
		{
			return true;
		}
	}
	else if (CheckData.CheckOperator == ENeonAILimbInjuredFlagOperator::NumGreater)
	{
		int InjuredState = static_cast<int>(InjuredFlags);
		int CurrentFlagNum = FMath::CountBits(InjuredState);
		int CheckFlagNum = FMath::CountBits(CheckData.CheckInjuredFlags);
		if (CurrentFlagNum > CheckFlagNum)
		{
			return true;
		}
	}
	else
	{
		int InjuredState = static_cast<int>(InjuredFlags);
		InjuredState &= static_cast<int>(CheckData.CheckInjuredFlags);
		int CurrentFlagNum = FMath::CountBits(InjuredState);
		if (CheckData.CheckOperator == ENeonAILimbInjuredFlagOperator::InSelectedFlags_NumGreater0)
		{
			return CurrentFlagNum > 0;
		}
		else if (CheckData.CheckOperator == ENeonAILimbInjuredFlagOperator::InSelectedFlags_NumGreater1)
		{
			return CurrentFlagNum > 1;
		}
		else if (CheckData.CheckOperator == ENeonAILimbInjuredFlagOperator::InSelectedFlags_NumGreater2)
		{
			return CurrentFlagNum > 2;
		}
		else if (CheckData.CheckOperator == ENeonAILimbInjuredFlagOperator::InSelectedFlags_NumGreater3)
		{
			return CurrentFlagNum > 3;
		}
	}
	return false;
}
