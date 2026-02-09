#include "TaskStateTreeCondition.h"

bool FTaskStateTreeConditionBase::GetResult() const { return bInvert ? !OnEvaluate() : OnEvaluate(); }
bool FTaskStateTreeConditionBase::OnEvaluate() const { return true; }

bool FTaskStateTreeCondition_Enum::OnEvaluate() const
{
	return EnumType ? (LeftValue == RightValue) : false;
}

bool FTaskStateTreeCondition_Int32::OnEvaluate() const
{
	switch (Operator)
	{
	case EGenericAICheck::Equal:
		return LeftValue == RightValue;
	case EGenericAICheck::Less:
		return LeftValue < RightValue;
	case EGenericAICheck::LessOrEqual:
		return LeftValue <= RightValue;
	case EGenericAICheck::Greater:
		return LeftValue > RightValue;
	case EGenericAICheck::GreaterOrEqual:
		return LeftValue >= RightValue;
	case EGenericAICheck::IsTrue:
		return true;
	default:
		return false;
	}
}

bool FTaskStateTreeCondition_Double::OnEvaluate() const
{
	switch (Operator)
	{
	case EGenericAICheck::Equal:
		return FMath::Abs(LeftValue - RightValue) <= 0.01f;
	case EGenericAICheck::Less:
		return LeftValue < RightValue;
	case EGenericAICheck::LessOrEqual:
		return LeftValue <= RightValue;
	case EGenericAICheck::Greater:
		return LeftValue > RightValue;
	case EGenericAICheck::GreaterOrEqual:
		return LeftValue >= RightValue;
	case EGenericAICheck::IsTrue:
		return true;
	default:
		return false;
	}
}
