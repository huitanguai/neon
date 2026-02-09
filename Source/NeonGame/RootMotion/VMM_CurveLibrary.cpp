// Copyright 2021-2022 yeqing. All Rights Reserved.


#include "RootMotion/VMM_CurveLibrary.h"
#include "RootMotion/VMM_Types.h"

#include "Animation/Skeleton.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimCompositeBase.h"
#include "Components/SkeletalMeshComponent.h"

int32 UVMM_CurveLibrary::GetNumberOfKeys(UAnimSequence* InAnimSequence)
{
	// Check the asset is valid
	if (InAnimSequence == nullptr)
	{
		return INDEX_NONE;
	}

	return InAnimSequence->GetNumberOfSampledKeys();
}

int32 UVMM_CurveLibrary::GetNumberOfFrames(UAnimSequence* InAnimSequence)
{
	// Check the asset is valid
	if (InAnimSequence == nullptr)
	{
		return INDEX_NONE;
	}

	return InAnimSequence->GetNumberOfSampledKeys();
}

float UVMM_CurveLibrary::GetSequenceLength(UAnimSequenceBase* InAnimSequence)
{
	// Check the asset is valid
	if (InAnimSequence == nullptr)
	{
		return 0.f;
	}

	return InAnimSequence->GetPlayLength();
}

int32 UVMM_CurveLibrary::GetFrameAtTime(UAnimSequence* InAnimSequence, const float Time)
{
	check(InAnimSequence);
	const int32& theNumberOfKeys = UVMM_CurveLibrary::GetNumberOfFrames(InAnimSequence);
	const float& theAnimLength = UVMM_CurveLibrary::GetSequenceLength(InAnimSequence);
	const float FrameTime = theNumberOfKeys > 1 ? theAnimLength / (float)(theNumberOfKeys - 1) : 0.0f;
	return FMath::Clamp(FMath::RoundToInt(Time / FrameTime), 0, theNumberOfKeys - 1);
}

float UVMM_CurveLibrary::GetTimeAtFrame(UAnimSequence* InAnimSequence, const int32 Frame)
{
	check(InAnimSequence);
	const int32& theNumberOfKeys = UVMM_CurveLibrary::GetNumberOfFrames(InAnimSequence);
	const float& theAnimLength = UVMM_CurveLibrary::GetSequenceLength(InAnimSequence);
	const float FrameTime = theNumberOfKeys > 1 ? theAnimLength / (float)(theNumberOfKeys - 1) : 0.0f;
	return FMath::Clamp(FrameTime * Frame, 0.0f, theAnimLength);
}

float UVMM_CurveLibrary::K2_GetMaxCurveTime(UAnimSequence* Anim, FName Name)
{
	if (!Anim)
	{
		return 0.f;
	}

	float LastCurveTime = 0.f;
	float LastCurveValue = 0.f;
#if WITH_EDITOR
	for (int Frame = 0; Frame < Anim->GetNumberOfSampledKeys(); Frame++)
	{
		const float CurveTime = Anim->GetTimeAtFrame(Frame);
		const float CurveValue = Anim->EvaluateCurveData(Name, CurveTime);

		if (CurveValue > LastCurveValue)
		{
			LastCurveValue = CurveValue;
			LastCurveTime = CurveTime;
		}
	}
#endif // WITH_EDITOR
	return LastCurveTime;
}

float UVMM_CurveLibrary::K2_EvaluateRuntimeCurve(float InEvaluatePos, const FRuntimeFloatCurve& InCurve)
{
	return InCurve.GetRichCurveConst()->Eval(InEvaluatePos);
}

void UVMM_CurveLibrary::K2_CalculateCurveRootMotion(float InDeltaSeconds, UAnimInstance* InAnimInstance, FTransform& OutRootMotion)
{
	// Check the animation instance is valid
	if (InAnimInstance == nullptr)
	{
		return;
	}
	
	// Check the owning mesh component is valid
	USkeletalMeshComponent* theMeshComponent = InAnimInstance->GetOwningComponent();
	if (theMeshComponent == nullptr)
	{
		return;
	}

	// Check the root motion transform is valid
	if (OutRootMotion.GetTranslation().IsNearlyZero() && OutRootMotion.GetRotation().IsIdentity())
	{
		return;
	}

	// Adjust the delta seconds multiply
	OutRootMotion.SetTranslation(OutRootMotion.GetTranslation() * InDeltaSeconds);
	OutRootMotion.SetRotation((OutRootMotion.Rotator() * InDeltaSeconds).Quaternion());

	// Convert to world space
	OutRootMotion = theMeshComponent->ConvertLocalRootMotionToWorld(OutRootMotion);
}

float UVMM_CurveLibrary::K2_GetCurveValueFromMontage(UAnimMontage* InAnimMontage, FName InCurveName, float InEvaluatePos, bool& OutHasCurve)
{
	return GetCurveValueFromMontage(InAnimMontage, InCurveName, InEvaluatePos, OutHasCurve);
}

float UVMM_CurveLibrary::GetCurveValueFromMontage(UAnimMontage* InAnimMontage, const FName& InCurveName, float InEvaluatePos, bool& OutHasCurve)
{
	// Check the animation montage is valid
	if (InAnimMontage == nullptr)
	{
		return 0.f;
	}

	// Check the slot track is valid
	if (InAnimMontage->SlotAnimTracks.Num() == 0)
	{
		return 0.f;
	}

	// Find the evaluate animation asset
	float theCompositeStartPos = 0.f;
	UAnimSequenceBase* theEvalAnimSequenceBase = nullptr;

	// Always evaluate first slot track
	for (const FAnimSegment& theAnimSegment : InAnimMontage->SlotAnimTracks[0].AnimTrack.AnimSegments)
	{
		if (theAnimSegment.IsInRange(InEvaluatePos))
		{
			theCompositeStartPos = theAnimSegment.StartPos;
			theEvalAnimSequenceBase = theAnimSegment.GetAnimReference();
			break;
		}
	}

	// Return the result
	return GetAnimationAssetCurveValue(Cast<UAnimSequence>(theEvalAnimSequenceBase), InCurveName, InEvaluatePos - theCompositeStartPos, &OutHasCurve);
}

bool UVMM_CurveLibrary::HasRotationCurve(UAnimMontage* InAnimMontage, const FName& InCurveName, FVector2d InEvaluatePos, bool& OutRight)
{
	bool bA = false;
	const float pA = GetCurveValueFromMontage(InAnimMontage, InCurveName, InEvaluatePos.X, bA);
	
	bool bB = false;
	const float pB = GetCurveValueFromMontage(InAnimMontage, InCurveName, InEvaluatePos.Y, bB);
	
	if (bA && bB)
	{
		OutRight = pB > pA;
		return true;
	}

	return false;
}

bool UVMM_CurveLibrary::HasRotationCurve(UAnimSequence* InAnimSequence, const FName& InCurveName, FVector2d InEvaluatePos, bool& OutRight)
{
	bool bA = false;
	const float pA = GetAnimationAssetCurveValue(InAnimSequence, InCurveName, InEvaluatePos.X, &bA);
	
	bool bB = false;
	const float pB = GetAnimationAssetCurveValue(InAnimSequence, InCurveName, InEvaluatePos.Y, &bB);
	
	if (bA && bB)
	{
		OutRight = pB > pA;
		return true;
	}

	return false;
}

float UVMM_CurveLibrary::K2_GetCurveValueFromSequence(UAnimSequence* InAnimSequence, FName InCurveName, float InEvaluatePos, bool& OutHasCurve)
{
	return GetAnimationAssetCurveValue(InAnimSequence, InCurveName, InEvaluatePos, &OutHasCurve);
}

float UVMM_CurveLibrary::GetAnimationAssetCurveValue(UAnimSequence* InAnimSequence, const FName& InCurveName, const float& InEvaluatePos, bool* OutHasCurve)
{
	// Always check the animation sequence is valid
	if (InAnimSequence == nullptr)
	{
		// Return the curve valid
		if (OutHasCurve != nullptr)
		{
			*OutHasCurve = false;
		}
		
		// Invalid
		//UE_LOG(LogVirtualMotionMatching, Warning, TEXT("UVMM_CurveLibrary::ConvertAnimCurveToRuntimeCurve, Invalid animation sequence asset."));
		return 0.f;
	}

#if WITH_EDITOR && 0
	// Check the curve data is valid
	const FFloatCurve* theFloatCurvePtr = GetFloatCurveClass(InAnimSequence, InCurveName);
	if (theFloatCurvePtr == nullptr || !theFloatCurvePtr->FloatCurve.HasAnyData())
	{
		// Return the curve valid
		if (OutHasCurve != nullptr)
		{
			*OutHasCurve = false;
		}

		// Invalid
		return 0.f;
	}

	// Get the keys reference
	const TArray<FRichCurveKey>& theCurveKeys = theFloatCurvePtr->FloatCurve.Keys;

	// Check the keys is valid
	if (theCurveKeys.Num() == 0)
	{
		// Return the curve valid
		if (OutHasCurve != nullptr)
		{
			*OutHasCurve = false;
		}
		return 0.f;
	}

	// Return the curve valid
	if (OutHasCurve != nullptr)
	{
		*OutHasCurve = true;
	}

	// Each every keys
	for (int32 KeyIndex = 1; KeyIndex < theCurveKeys.Num(); KeyIndex++)
	{
		const FRichCurveKey& keyA = theCurveKeys[KeyIndex - 1];
		const FRichCurveKey& keyB = theCurveKeys[KeyIndex];

		// Check value range
		if (FMath::IsNearlyEqual(InEvaluatePos, keyA.Time, KINDA_SMALL_NUMBER))
		{
			return keyA.Value;
		}
		else if (FMath::IsNearlyEqual(InEvaluatePos, keyB.Time, KINDA_SMALL_NUMBER))
		{
			return keyB.Value;
		}
		else if (FMath::IsWithinInclusive(InEvaluatePos, keyA.Time, keyB.Time))
		{
			// Calculate the weight
			const float theWeight = (InEvaluatePos - keyA.Time) / (keyB.Time - keyA.Time);

			// Return the result
			return keyA.Value + (keyB.Value - keyA.Value) * theWeight;
		}
	}

	// Return default value
	return theCurveKeys.Last().Value;
#else

	// Check the curve data is valid
	if (!InAnimSequence->HasCurveData(InCurveName, false))
	{
		return 0.f;
	}

	// Flag the curve is valid
	if (OutHasCurve != nullptr)
	{
		*OutHasCurve = true;
	}

	// Evaluate the curve data
	const float theCurveValue = InAnimSequence->EvaluateCurveData(InCurveName, InEvaluatePos);

	// Return the result
	return theCurveValue;
#endif
}

void UVMM_CurveLibrary::K2_MarkPackageDirty(UObject* Asset)
{
#if WITH_EDITOR
	if (Asset)
	{
		Asset->MarkPackageDirty();
	}
#endif
}
