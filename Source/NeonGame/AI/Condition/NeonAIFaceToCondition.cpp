#include "NeonAIFaceToCondition.h"

#include "AI/NeonAIBlueprintLibrary.h"

#if WITH_EDITOR
FText FNeonAIFaceToCondition::GetDescription() const
{
	return FText::FromString("Is Face To");
}
#endif

FWorldConditionResult FNeonAIFaceToCondition::IsTrue(const FWorldConditionContext& Context) const
{
	FWorldConditionResult Result(EWorldConditionResultValue::IsFalse, bCanCacheResult);
	if (const FNeonAIConditionAITransformData* AITransformData = Context.GetContextDataPtr<FNeonAIConditionAITransformData>(AITransformDataRef))
	{
		if (const FNeonAIConditionTargetData* TargetData = Context.GetContextDataPtr<FNeonAIConditionTargetData>(TargetDataRef))
		{
			if (TargetData->bPassTargetCheck)
			{
				Result.Value = EWorldConditionResultValue::IsTrue;
			}
			else
			{
				const FVector MyLocation = AITransformData->AILocation;
				const FVector MyForward = AITransformData->AIRotation.Vector();
				FVector TargetLocation = TargetData->TargetActor.IsValid() ? TargetData->TargetActor->GetActorLocation() : TargetData->TargetLocation;
				if (FAISystem::IsValidLocation(TargetLocation) && FAISystem::IsValidLocation(MyLocation))
				{
					const FVector ToTarget = (TargetLocation - MyLocation).GetSafeNormal();
					const float AngleDifference = UNeonAIBlueprintLibrary::GetAngleDifferenceBetweenTwoVector(MyForward, ToTarget);

					const float CheckMinAngle = Query.MinAngle <= Query.MaxAngle ? Query.MinAngle : Query.MaxAngle;
					const float CheckMaxAngle = Query.MinAngle <= Query.MaxAngle ? Query.MaxAngle : Query.MinAngle;

					if (AngleDifference >= CheckMinAngle && AngleDifference <= CheckMaxAngle)
					{
						Result.Value = EWorldConditionResultValue::IsTrue;
					}
					else
					{
						Result.Value = EWorldConditionResultValue::IsFalse;
					}
				}
			}
		}
	}
		
	return Result;
}
