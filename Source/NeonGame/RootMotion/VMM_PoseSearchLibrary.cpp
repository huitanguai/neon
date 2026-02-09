// Copyright 2021-2022 yeqing. All Rights Reserved.


#include "RootMotion/VMM_PoseSearchLibrary.h"
#include "RootMotion/VMM_CurveLibrary.h"
#include "RootMotion/VMM_Types.h"
#include "Curves/RichCurve.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimCompositeBase.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "MotionWarpingComponent.h"

DECLARE_CYCLE_STAT(TEXT("Compare Poses"), STAT_MMComparePoses, STATGROUP_VirtualMotionMatching);
DECLARE_CYCLE_STAT(TEXT("Compare Poses Montage"), STAT_MMComparePosesMontage, STATGROUP_VirtualMotionMatching);
DECLARE_CYCLE_STAT(TEXT("Compare Poses Sequences"), STAT_MMComparePosesSequences, STATGROUP_VirtualMotionMatching);
DECLARE_CYCLE_STAT(TEXT("Calculate Previous Pose Distance"), STAT_MMCalculatePreviousPoseDistance, STATGROUP_VirtualMotionMatching);


bool UVMM_PoseSearchLibrary::ComparePoses(const float& InPreviousPoseDistance
	, const FVector2D& InLastCurveKey, const FVector2D& InCurrentCurveKey, float& OutPos, float& OutPosValue)
{
	SCOPE_CYCLE_COUNTER(STAT_MMComparePoses);

	// Ignore invalid key value
	if (InCurrentCurveKey.Y == 0.f || InLastCurveKey.Y == 0.f)
	{
		return false;
	}

	// Calculate the delta distance
	const float theDeltaDist = InPreviousPoseDistance - InCurrentCurveKey.Y;

	// Compare values ​​closer to 0
	if (FMath::Abs(OutPosValue) > FMath::Abs(theDeltaDist))
	{
		OutPosValue = theDeltaDist;
		OutPos = InCurrentCurveKey.X;

		// Fast path
		if (FMath::IsNearlyEqual(OutPosValue, 0.f, 0.1f))
		{
			return true;
		}
	}

	// Fast path, check the time range is valid
	if (InCurrentCurveKey.Y >= InLastCurveKey.Y)
	{
		if (FMath::IsWithinInclusive(InPreviousPoseDistance, InLastCurveKey.Y, InCurrentCurveKey.Y))
		{
			// Calculate the weight
			const float theValueRange = InCurrentCurveKey.Y - InLastCurveKey.Y;
			const float theWeight = theValueRange == 0.f ? 0.f : (InPreviousPoseDistance - InLastCurveKey.Y) / theValueRange;

			// Return the compare result
			OutPos = InLastCurveKey.X + (InCurrentCurveKey.X - InLastCurveKey.X) * theWeight;
			return true;
		}
	}
	else if (FMath::IsWithinInclusive(InPreviousPoseDistance, InCurrentCurveKey.Y, InLastCurveKey.Y))
	{
		// Calculate the weight
		const float theValueRange = InLastCurveKey.Y - InCurrentCurveKey.Y;
		const float theWeight = theValueRange == 0.f ? 0.f : (InPreviousPoseDistance - InCurrentCurveKey.Y) / theValueRange;

		// Return the compare result
		OutPos = InLastCurveKey.X + (InCurrentCurveKey.X - InLastCurveKey.X) * theWeight;
		return true;
	}

	// Return the compare result
	return false;
}

float UVMM_PoseSearchLibrary::ComparePoses(const float& InPreviousPoseDistance, const FRichCurve* InFuturePoseCurve)
{
	SCOPE_CYCLE_COUNTER(STAT_MMComparePoses);

	// Define the matching pose data
	float theMatchingPoseValue = 1e6f;
	float theMatchingPosePosition = -1.f;

	// Each every key
	for (int32 KeyIndex = 1; KeyIndex < InFuturePoseCurve->Keys.Num(); KeyIndex++)
	{
		const FRichCurveKey& theCurveKey = InFuturePoseCurve->Keys[KeyIndex];
		const FRichCurveKey& theCurveLastKey = InFuturePoseCurve->Keys[KeyIndex - 1];

		// Ignore invalid key value
		if (theCurveKey.Value == 0.f || theCurveLastKey.Value == 0.f)
		{
			continue;
		}

		// Calculate the delta distance
		const float theDeltaDist = InPreviousPoseDistance - theCurveKey.Value;

		// Compare values ​​closer to 0
		if (FMath::Abs(theMatchingPoseValue) > FMath::Abs(theDeltaDist))
		{
			theMatchingPoseValue = theDeltaDist;
			theMatchingPosePosition = theCurveKey.Time;

			// Fast path
			if (FMath::IsNearlyEqual(theMatchingPoseValue, 0.f, 0.1f))
			{
				return theMatchingPosePosition;
			}
		}

		// Fast path, check the time range is valid
		if (theCurveKey.Value >= theCurveLastKey.Value)
		{
			if (FMath::IsWithinInclusive(InPreviousPoseDistance, theCurveLastKey.Value, theCurveKey.Value))
			{
				// Calculate the weight
				const float theValueRange = theCurveKey.Value - theCurveLastKey.Value;
				const float theWeight = theValueRange == 0.f ? 0.f : (InPreviousPoseDistance - theCurveLastKey.Value) / theValueRange;

				// Return the compare result
				return theCurveLastKey.Time + (theCurveKey.Time - theCurveLastKey.Time) * theWeight;
			}
		}
		else if (FMath::IsWithinInclusive(InPreviousPoseDistance, theCurveKey.Value, theCurveLastKey.Value))
		{
			// Calculate the weight
			const float theValueRange = theCurveLastKey.Value - theCurveKey.Value;
			const float theWeight = theValueRange == 0.f ? 0.f : (InPreviousPoseDistance - theCurveKey.Value) / theValueRange;

			// Return the compare result
			return theCurveLastKey.Time + (theCurveKey.Time - theCurveLastKey.Time) * theWeight;
		}
	}

	// Return the compare result
	return theMatchingPosePosition;
}

float UVMM_PoseSearchLibrary::ComparePoses(const float& InEvaluatePos, const FRichCurve* InPreviousPoseCurve, const FRichCurve* InFuturePoseCurve)
{
	// Define the previous pose distance
	float thePreviousPoseDistance = 0.f;

	{
		SCOPE_CYCLE_COUNTER(STAT_MMCalculatePreviousPoseDistance);

		// Each every key
		for (int32 KeyIndex = 1; KeyIndex < InPreviousPoseCurve->Keys.Num(); KeyIndex++)
		{
			const FRichCurveKey& theCurveKey = InPreviousPoseCurve->Keys[KeyIndex];
			const FRichCurveKey& theCurveLastKey = InPreviousPoseCurve->Keys[KeyIndex - 1];

			// Ignore invalid key value
			if (theCurveKey.Value == 0.f || theCurveLastKey.Value == 0.f)
			{
				continue;
			}

			// Check the range
			if (FMath::IsWithinInclusive(InEvaluatePos, theCurveLastKey.Time, theCurveKey.Time))
			{
				// Calculate the weight
				const float theWeight = (InEvaluatePos - theCurveLastKey.Time) / (theCurveKey.Time - theCurveLastKey.Time);

				// Return the result
				thePreviousPoseDistance = theCurveLastKey.Value + (theCurveKey.Value - theCurveLastKey.Value) * theWeight;
				break;
			}
			else if (InEvaluatePos <= theCurveKey.Time)
			{
				thePreviousPoseDistance = theCurveKey.Value;
				break;
			}
		}

		// Check the pose distance is valid
		if (thePreviousPoseDistance == 0.f)
		{
			return 0.f;
		}
	}

	// Return compare result
	return ComparePoses(thePreviousPoseDistance, InFuturePoseCurve);
}

float UVMM_PoseSearchLibrary::ComparePosesAsMontage(float InEvaluatePos, UAnimMontage* InPreviousMontage, UAnimMontage* InFutureAnimMontage
	, const FName& InReferenceCurveName, const TMap<float, FName>& InPoseDistanceCurvesMap)
{
	//SCOPE_CYCLE_COUNTER(STAT_MMComparePosesMontage);

	// Check the animation montage is valid
	if (InPreviousMontage == nullptr || InPreviousMontage->SlotAnimTracks.Num() == 0)
	{
		return 0.f;
	}

	// Check the animation montage is valid
	if (InFutureAnimMontage == nullptr || InFutureAnimMontage->SlotAnimTracks.Num() == 0)
	{
		return 0.f;
	}

	// Find the previous animation asset
	UAnimSequenceBase* thePreviousAnimSequenceBase = nullptr;

	// Always evaluate first slot track
	for (const FAnimSegment& theAnimSegment : InPreviousMontage->SlotAnimTracks[0].AnimTrack.AnimSegments)
	{
		if (theAnimSegment.IsInRange(InEvaluatePos))
		{
			thePreviousAnimSequenceBase = theAnimSegment.GetAnimReference();
			break;
		}
	}

	// Check previous animation asset is valid
	if (thePreviousAnimSequenceBase == nullptr)
	{
		return 0.f;
	}

	// Find the evaluate animation asset
	float theCompositeStartPos = 0.f;
	UAnimSequenceBase* theEvalAnimSequenceBase = nullptr;

	// Always evaluate first slot track
	for (const FAnimSegment& theAnimSegment : InFutureAnimMontage->SlotAnimTracks[0].AnimTrack.AnimSegments)
	{
		theCompositeStartPos = theAnimSegment.AnimStartTime;
		theEvalAnimSequenceBase = theAnimSegment.GetAnimReference();
	}

	return ComparePosesAsAnimation(InEvaluatePos, Cast<UAnimSequence>(thePreviousAnimSequenceBase), Cast<UAnimSequence>(theEvalAnimSequenceBase), InReferenceCurveName, InPoseDistanceCurvesMap);
}

float UVMM_PoseSearchLibrary::ComparePosesAsAnimation(float InEvaluatePos, UAnimSequence* InPreviousAnimSequnece, UAnimSequence* InFutureAnimSequnece
	, const FName& InReferenceCurveName, const TMap<float, FName>& InPoseDistanceCurvesMap)
{
	SCOPE_CYCLE_COUNTER(STAT_MMComparePosesSequences);

	// Check the previous animation sequence is valid
	if (InPreviousAnimSequnece == nullptr)
	{
		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("UVMM_PoseSearchLibrary::ComparePosesAsAnimation, Invalid previous animation."));
		return -1.f;
	}

	// Check the future animation sequence is valid
	if (InFutureAnimSequnece == nullptr)
	{
		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("UVMM_PoseSearchLibrary::ComparePosesAsAnimation, Invalid previous animation."));
		return -1.f;
	}

	// Check the pose distance curves is valid
	if (InPoseDistanceCurvesMap.Num() == 0)
	{
		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("UVMM_PoseSearchLibrary::ComparePosesAsAnimation, Invalid pose distance curves."));
		return -1.f;
	}

	// Evaluate the reference curve value
	float theReferenceCurveValue = 0.f;
#if 0
	// Find the reference curve
	FRuntimeFloatCurve theReferenceCurve;
	if (!UVMM_CurveLibrary::ConvertAnimCurveToRuntimeCurve(InPreviousAnimSequnece, theReferenceCurve, InReferenceCurveName))
	{
		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("UVMM_PoseSearchLibrary::ComparePosesAsAnimation, Invalid reference curve."));
		return -1.f;
	}

	const TArray<FRichCurveKey>& theReferenceKeys = theReferenceCurve.GetRichCurveConst()->Keys;
	for (int32 KeyIndex = 0; KeyIndex < theReferenceKeys.Num(); KeyIndex++)
	{
		const FRichCurveKey& theCurveKey = theReferenceKeys[KeyIndex];
		if (theReferenceKeys.IsValidIndex(KeyIndex + 1))
		{
			const FRichCurveKey& theNextCurveKey = theReferenceKeys[KeyIndex];
			if (InEvaluatePos >= theCurveKey.Time
				|| FMath::IsWithinInclusive(InEvaluatePos, theCurveKey.Time, theNextCurveKey.Time))
			{
				theReferenceCurveValue = theNextCurveKey.Value;
				break;
			}
		}
		else
		{
			theReferenceCurveValue = theCurveKey.Value;
			break;
		}
	}
#else
	// Check the curve data is valid
	bool bHasCurveData = false;
	theReferenceCurveValue = UVMM_CurveLibrary::GetAnimationAssetCurveValue(InPreviousAnimSequnece, InReferenceCurveName, InEvaluatePos, &bHasCurveData);
	if (!bHasCurveData)
	{
		return theReferenceCurveValue;
	}

#endif

#if 0
	// Find the desired pose distance curve
	for (const TPair<float, FName>& thePair : InPoseDistanceCurvesMap)
	{
		// Check the value is equal
		if (!FMath::IsNearlyEqual(thePair.Key, theReferenceCurveValue, 0.001f))
		{
			continue;
		}

		// Find the pose distance curve
		const FRichCurve* theFuturePoseDistanceCurve = &UVMM_CurveLibrary::GetFloatCurveClass<float, FFloatCurve>(InFutureAnimSequnece, thePair.Value)->FloatCurve;
		const FRichCurve* thePreviousPoseDistanceCurve = &UVMM_CurveLibrary::GetFloatCurveClass<float, FFloatCurve>(InPreviousAnimSequnece, thePair.Value)->FloatCurve;
		if (theFuturePoseDistanceCurve != nullptr && thePreviousPoseDistanceCurve != nullptr)
		{
			break;
		}

		// Check the pose distance is valid
		if (theFuturePoseDistanceCurve->IsEmpty() || thePreviousPoseDistanceCurve->IsEmpty())
		{
			return -1.f;
		}

		// Return the desired result
		return ComparePoses(InEvaluatePos, thePreviousPoseDistanceCurve, theFuturePoseDistanceCurve);
	}
#else
	// Find the desired pose distance curve
	for (const TPair<float, FName>& thePair : InPoseDistanceCurvesMap)
	{
		// Check the value is equal
		if (!FMath::IsNearlyEqual(thePair.Key, theReferenceCurveValue, 0.001f))
		{
			continue;
		}

		// Calculate the previous pose distance
		bool bHasPreviousCurveData = false;
		const float thePreviousPoseDistance = UVMM_CurveLibrary::GetAnimationAssetCurveValue(InPreviousAnimSequnece, thePair.Value, InEvaluatePos, &bHasPreviousCurveData);

		// Check the previous pose distance curve is valid
		if (bHasPreviousCurveData == false)
		{
			return -1.f;
		}

		// Define the pose distance data
		float theComparePosTime = -1.f;
		float theComparePosDistance = 1e6f;
		FVector2D theLastPoseKey(0.f, 0.f);

		// Get the animation asset data
		const int32& theNumberOfKeys = UVMM_CurveLibrary::GetNumberOfFrames(InFutureAnimSequnece);

		// Each every pose keys
		for (int32 KeyIndex = 0; KeyIndex < theNumberOfKeys; KeyIndex++)
		{
			// Define the pose key 
			FVector2D thePoseKey(0.f, 0.f);

			// Evaluate the key time
			thePoseKey.X = UVMM_CurveLibrary::GetTimeAtFrame(InFutureAnimSequnece, KeyIndex);

			// Evaluate the pose distance
			thePoseKey.Y = InFutureAnimSequnece->EvaluateCurveData(thePair.Value, thePoseKey.X);

			// Return the desired result
			if (ComparePoses(thePreviousPoseDistance, theLastPoseKey, thePoseKey, theComparePosTime, theComparePosDistance))
			{
				return theComparePosTime;
			}

			// Cache the last pose key
			theLastPoseKey = thePoseKey;
		}

		// Failed
		return theComparePosTime;
	}
#endif

	// Failed
	return -1.f;
}

float UVMM_PoseSearchLibrary::ComparePosesAsMontageInstance(const UAnimInstance* AnimInstance, const FAnimMontageInstance* LeaderMontageInstance
	, UAnimMontage* FollowMontage, const TArray<FBoneReference>& Bones, const TArray<FFloatRange>& SearchRanges,
	bool bUseComponentSpace /*= false*/)
{
	if (!AnimInstance || !LeaderMontageInstance || !LeaderMontageInstance->IsValid() || !FollowMontage)
	{
		return -1.f;
	}

	const UAnimSequence* LeaderAnimSequence = nullptr;
	float theLeaderMontagePosition = LeaderMontageInstance->GetPosition();
	{
		const int32 theMontageSectionIndex = LeaderMontageInstance->Montage->GetSectionIndexFromPosition(theLeaderMontagePosition);
		if (theMontageSectionIndex == INDEX_NONE)
		{
			return -1.f;
		}

		FCompositeSection& theCompositeSection = LeaderMontageInstance->Montage->GetAnimCompositeSection(theMontageSectionIndex);
		LeaderAnimSequence = Cast<UAnimSequence>(theCompositeSection.GetLinkedSequence());
		//@FZJ:要乘以源动画的rate scale，否则时长不对。
		theLeaderMontagePosition *= LeaderAnimSequence->RateScale;
	}

	const UAnimSequence* FollowAnimSequence = nullptr;
	{
		FCompositeSection& theCompositeSection = FollowMontage->GetAnimCompositeSection(0);
		FollowAnimSequence = Cast<UAnimSequence>(theCompositeSection.GetLinkedSequence());
	}

	if (LeaderAnimSequence == nullptr || FollowAnimSequence == nullptr)
	{
		return -1.f;
	}

	return ComparePosesAsAnimSequence(LeaderAnimSequence, theLeaderMontagePosition,FollowAnimSequence, SearchRanges, Bones, bUseComponentSpace);
}

float UVMM_PoseSearchLibrary::ComparePosesAsAnimSequence(const UAnimSequence* LeaderAnimSequence, float theLeaderMontagePosition,const UAnimSequence* FollowAnimSequence, const TArray<FFloatRange>& SearchRanges, const TArray<FBoneReference>& Bones, bool bUseComponentSpace)
{
	// Define the sequence attributes
	const float theSequenceLength = FollowAnimSequence->GetPlayLength();
	const double theSampleInterval = FollowAnimSequence->GetSamplingFrameRate().AsInterval();

	// Define the search time ranges
	TArray<FFloatRange> theSearchRanges = SearchRanges;
	if (theSearchRanges.IsEmpty())
	{
		theSearchRanges.Add(FFloatRange::Inclusive(0.f, theSequenceLength));
	}

	// If the search ranges is empty, return false
	if (theSearchRanges.IsEmpty())
	{
		return INDEX_NONE;
	}

	TPair<float, float> CostKey = { -1.f, FLT_MAX };

	// Check the asset skeleton is valid
	const USkeleton* theSkeleton = FollowAnimSequence->GetSkeleton();
	check(theSkeleton);
	const FReferenceSkeleton& RefSkeleton = theSkeleton->GetReferenceSkeleton();
	int32 NumBones = RefSkeleton.GetNum();

	//递归查询骨骼component空间的位置
	TFunction<FTransform(const UAnimSequence*, int32, float)> GetLocalTransformRecursive
		= [&](const UAnimSequence* AnimSequence, int32 Index, float TimeInSeconds) -> FTransform
	{
		if (Index <= 0 || Index >= RefSkeleton.GetNum())
		{
			return FTransform::Identity;
		}
		FTransform LocalTransform;
		FSkeletonPoseBoneIndex PoseBoneIndex(Index);
		FAnimExtractContext ExtractContext(TimeInSeconds, false);
		AnimSequence->GetBoneTransform(LocalTransform, PoseBoneIndex, ExtractContext, false);

		int32 ParentIndex = RefSkeleton.GetParentIndex(Index);
		{
			FTransform ParentCSTransform = GetLocalTransformRecursive(AnimSequence, ParentIndex, TimeInSeconds);
			FTransform ComponentSpaceTransform = LocalTransform * ParentCSTransform;
			return ComponentSpaceTransform;
		}
	};
	//可以提前缓存当前Pose，节省性能
	TMap<int32, FTransform> LeaderAnimationSearchPoses;
	for (const FBoneReference& theBoneReference : Bones)
	{
		int32 BoneIdx = theSkeleton->GetReferenceSkeleton().FindBoneIndex(theBoneReference.BoneName);
		if (bUseComponentSpace)
		{
			LeaderAnimationSearchPoses.Add(BoneIdx) = GetLocalTransformRecursive(LeaderAnimSequence, BoneIdx, theLeaderMontagePosition);
		}
		else
		{
			FTransform& LeaderTransfromRef = LeaderAnimationSearchPoses.Add(BoneIdx);
			LeaderAnimSequence->GetBoneTransform(LeaderTransfromRef, FSkeletonPoseBoneIndex(BoneIdx), theLeaderMontagePosition, false);
		}

	}
	// Iterate through the search ranges
	for (const FFloatRange& theSearchRange : theSearchRanges)
	{
		// Clamp the search range
		const float theStart = FMath::Clamp(theSearchRange.GetLowerBoundValue(), 0.f, theSequenceLength);
		const float theEnd = FMath::Clamp(theSearchRange.GetUpperBoundValue(), 0.f, theSequenceLength);

		// Check the search range is valid
		if (theStart > theEnd)
		{
			continue;
		}

		// Define the accumulate pose time, x is last pose time, y is current pose time
		FVector2f thePoseTimeRange(0.f);

		// Try sample each animation pose
		while (thePoseTimeRange.Y <= (theEnd + UE_KINDA_SMALL_NUMBER))
		{
			// Clamp the pose time
			thePoseTimeRange.Y = FMath::Clamp(thePoseTimeRange.Y, theStart, theEnd);

			// Define the accumulate pose cost
			float thePosCost = 0.f;

			// Iterate through the bones
			for (const FBoneReference& theBoneReference : Bones)
			{
				// Get the bone index for the reference skeleton
				const FSkeletonPoseBoneIndex theBoneIndex(theSkeleton->GetReferenceSkeleton().FindBoneIndex(theBoneReference.BoneName));
				//const int32 theBoneIndex = InAnimInstance->GetRequiredBones().GetPoseBoneIndexForBoneName(theBoneReference.BoneName);
				// Define the leader bone transform
				FTransform theLeaderBoneTransform = LeaderAnimationSearchPoses[theBoneIndex.GetInt()];
				FTransform theTrajectoryBoneTransform = FTransform::Identity;
				if (bUseComponentSpace)
				{
					//theLeaderBoneTransform = LeaderAnimationSearchPoses[];
					theTrajectoryBoneTransform = GetLocalTransformRecursive(FollowAnimSequence, theBoneIndex.GetInt(), thePoseTimeRange.Y);
				}
				else
				{
					// Get the bone transform for leader pose
					/*LeaderAnimSequence->GetBoneTransform(theLeaderBoneTransform, theBoneIndex, theLeaderMontagePosition, false);*/
					// Get the bone transform for trajectory pose
					FollowAnimSequence->GetBoneTransform(theTrajectoryBoneTransform, theBoneIndex, thePoseTimeRange.Y, false);
				}
				// Calculate the distance
				thePosCost += FVector::DistSquared(theLeaderBoneTransform.GetLocation(), theTrajectoryBoneTransform.GetLocation());

			}

			// If the cost is zero, we can return the time
			if (thePosCost <= 1.f)
			{
				CostKey = { thePoseTimeRange.Y, thePosCost };
				return CostKey.Key;
			}

			// Compare the cost with the min cost
			if (CostKey.Value >= thePosCost)
			{
				CostKey = { thePoseTimeRange.Y, thePosCost };
			}

			// Increment the pose time
			thePoseTimeRange.X = thePoseTimeRange.Y;
			thePoseTimeRange.Y += theSampleInterval;
		}
	}

	return CostKey.Key / FollowAnimSequence->RateScale;
}

float UVMM_PoseSearchLibrary::TrajectoryPose(const UAnimInstance* AnimInstance, const UAnimSequence* Asset, const TArray<FFloatRange>& SearchRanges, const TArray<FName>& Bones, float& OutCost)
{
	if (!AnimInstance || !Asset)
	{
		return 0.f;
	}

	// Define the sequence attributes
	const float theSequenceLength = Asset->GetPlayLength();
	const double theSampleInterval = Asset->GetSamplingFrameRate().AsInterval();


	// If the search ranges is empty, return false
	if (SearchRanges.IsEmpty())
	{
		return 0.f;
	}

	TPair<float, float> CostKey = { -1.f, FLT_MAX };

	// Check the asset skeleton is valid
	const USkeleton* theSkeleton = Asset->GetSkeleton();
	check(theSkeleton);

	USkeletalMeshComponent* SkeletalMeshComponent = AnimInstance->GetOwningComponent();
	if (SkeletalMeshComponent == nullptr)
	{
		return 0.f;
	}

	// Iterate through the search ranges
	for (const FFloatRange& theSearchRange : SearchRanges)
	{
		// Clamp the search range
		const float theStart = FMath::Clamp(theSearchRange.GetLowerBoundValue(), 0.f, theSequenceLength);
		const float theEnd = FMath::Clamp(theSearchRange.GetUpperBoundValue(), 0.f, theSequenceLength);

		// Check the search range is valid
		if (theStart > theEnd)
		{
			continue;
		}

		// Define the accumulate pose time, x is last pose time, y is current pose time
		FVector2f thePoseTimeRange(0.f);

		// Try sample each animation pose
		while (thePoseTimeRange.Y <= (theEnd + UE_KINDA_SMALL_NUMBER))
		{
			// Clamp the pose time
			thePoseTimeRange.Y = FMath::Clamp(thePoseTimeRange.Y, theStart, theEnd);

			// Define the accumulate pose cost
			float thePosCost = 0.f;

			// Iterate through the bones
			for (const FName& theBoneName : Bones)
			{
				// Get the bone index for the reference skeleton
				const FSkeletonPoseBoneIndex theBoneIndex(theSkeleton->GetReferenceSkeleton().FindBoneIndex(theBoneName));
				//const int32 theBoneIndex = InAnimInstance->GetRequiredBones().GetPoseBoneIndexForBoneName(theBoneName);

				// Get the bone transform for leader pose
				FTransform theLeaderBoneTransform = SkeletalMeshComponent->GetSocketTransform(theBoneName, RTS_Component);

				// Get the bone transform for trajectory pose
				FTransform theTrajectoryBoneTransform = FTransform::Identity;

				Asset->GetBoneTransform(theTrajectoryBoneTransform, theBoneIndex, thePoseTimeRange.Y, false);

				// Calculate the distance
				thePosCost += FVector::DistSquared(theLeaderBoneTransform.GetLocation(), theTrajectoryBoneTransform.GetLocation());
			}

			// If the cost is zero, we can return the time
			if (thePosCost <= 1.f)
			{
				CostKey = { thePoseTimeRange.Y, thePosCost };
				return true;
			}

			// Compare the cost with the min cost
			if (CostKey.Value >= thePosCost)
			{
				CostKey = { thePoseTimeRange.Y, thePosCost };
			}

			// Increment the pose time
			thePoseTimeRange.X = thePoseTimeRange.Y;
			thePoseTimeRange.Y += theSampleInterval;
		}
	}

	OutCost = CostKey.Value;

	return CostKey.Key;
}

bool UVMM_PoseSearchLibrary::ExportCSPose(const UAnimInstance* AnimInstance, UAnimSequence* Asset, float InEvaluatePos, FCSPose<FCompactPose>& OutPose, const TArray<FName>& Bones)
{
	if (Asset && AnimInstance)
	{
		const FBoneContainer& FullBoneContainer = AnimInstance->GetRequiredBones();
		TArray<FBoneIndexType> RequiredBoneIndexArray = { 0 };

		for (const FName& BoneName : Bones)
		{
			const int32 BoneIndex = FullBoneContainer.GetPoseBoneIndexForBoneName(BoneName);
			if (BoneIndex != INDEX_NONE)
			{
				RequiredBoneIndexArray.Add((FBoneIndexType)BoneIndex);
			}
		}

		FullBoneContainer.GetReferenceSkeleton().EnsureParentsExistAndSort(RequiredBoneIndexArray);

		FBoneContainer LimitedBoneContainer(RequiredBoneIndexArray, UE::Anim::FCurveFilterSettings(UE::Anim::ECurveFilterMode::DisallowAll), *FullBoneContainer.GetAsset());

		UMotionWarpingUtilities::ExtractComponentSpacePose(Asset, LimitedBoneContainer, InEvaluatePos, false, OutPose);
		return true;
	}

	return false;
}
