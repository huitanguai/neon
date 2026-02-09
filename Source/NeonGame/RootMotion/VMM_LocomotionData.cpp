// Copyright 2021-2022 yeqing. All Rights Reserved.


#include "RootMotion/VMM_LocomotionData.h"
#include "Kismet/KismetStringLibrary.h"

#if WITH_EDITOR
#include "Misc/ScopedSlowTask.h"
#endif // WITH_EDITOR
#include "PhysicsEngine/PhysicsAsset.h"
#include "HAL/IConsoleManager.h"
#include "Engine/SkeletalMesh.h"

#include "Chooser/Public/IObjectChooser.h"
#include "Chooser/Public/ChooserFunctionLibrary.h"
#include "ObjectChooser_Asset.h"
#include "OutputStructColumn.h"
#include "Animation/AnimMontage.h"


static const FName CURVENAME_FootWeight = FName(TEXT("FootWeight"));
static const FName CURVENAME_FootPosition = FName(TEXT("FootPosition"));

static TAutoConsoleVariable<int32> CVarLocomotionData_LockGaitParamsIndex(TEXT("a.AnimSkill.Locomotion.LockGaitParamsIndex"), INDEX_NONE, TEXT("Lock the desired gait params index"));
static TAutoConsoleVariable<int32> CVarLocomotionData_LockPivotStep(TEXT("a.AnimSkill.Locomotion.LockPivotStep"), INDEX_NONE, TEXT("Lock the desired Params direction"));
static TAutoConsoleVariable<int32> CVarLocomotionData_LockStartStep(TEXT("a.AnimSkill.Locomotion.LockStartStep"), INDEX_NONE, TEXT("Lock the desired Params direction"));
static TAutoConsoleVariable<int32> CVarLocomotionData_LockTurnInPlace(TEXT("a.AnimSkill.Locomotion.LockTurnInPlace"), INDEX_NONE, TEXT("Lock the desired Params direction"));

#define LOCTEXT_NAMESPACE "VMM_LocomotionData"
UVMM_LocomotionData::UVMM_LocomotionData(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)

	, DataName(NAME_None)
	, DataIndex(0)

	, FootWeightCurveName(CURVENAME_FootWeight)
	, FootPositionCurveName(CURVENAME_FootPosition)
	, AimOffset(nullptr)

	, ResponseRandomTransitionIndexRange(0)

	, bResponseTurnInPlace(true)
	, bResponseStopTurnInPlace(false)
	, ResponseTurnInPlaceIntervalTime(0.2f)
	, ResponseTurnInPlaceAngleRange(FVector2D(-70.f, 70.f))
	, ResponseRandomTurnInPlaceIndexRange(INDEX_NONE)

	, bResponseStartStep(true)
	, bResponseStartStepWaitTurn(false)
	, bResponseStartStepWaitFootLock(false)
	, ResponseStartAfterTurnTime(0.11f)
	, ResponseStartAfterStopTime(0.2f)

	, bUpdateCircle(false)
	, bResponseCircle(false)
	, bResponseCircleInLookingMode(false)

	, bResponsePivotStep(true)
	, bResponsePivotStartStep(false)
	, bResponsePivotStop(true)
	, ResponsePivotAngle(120.f)
	, ResponsePivotAsMovingWeightFromStop(0.5f)
	, ResponsePivotAsMovingBlendTimeFromStop(0.2f)

	, bResponseStopStep(true)
	, BasePose(nullptr)
{
	// Initialize pose distance curves name
	{
		FName& theLeftFootName = PoseDistanceCurvesNameMap.FindOrAdd(-1.f);
		theLeftFootName = "Foot_L";
	}
	{
		FName& theLeftFootName = PoseDistanceCurvesNameMap.FindOrAdd(1.f);
		theLeftFootName = "Foot_R";
	}

#if WITH_EDITORONLY_DATA
	Skeleton = nullptr;
	PhysicsAsset = nullptr;
#endif // WITH_EDITORONLY_DATA
}

const FName UVMM_LocomotionData::GetDataName() const
{
	return GetFName();
	//return DataName;
}

bool UVMM_LocomotionData::CanUseChooserTableLocomotionData() const
{
	return AnimationChooser != nullptr;
}

uint8 UVMM_LocomotionData::GetMovementGaitToGaitAxis(EMovementGait InGait) const
{
	switch (InGait)
	{
		case EMovementGait::Walk:
			return 0;

		case EMovementGait::Run:
			return 1;

		case EMovementGait::Sprint:
			return 2;

		default:
			return 0;
	}
}

EMovementGait UVMM_LocomotionData::GetMovementGaitAxis(const FIntPoint& InGatAxisRange ,ELocomotionStatus InStatus,
	const bool IsHasMovementInput) const
{
	return static_cast<EMovementGait>(InGatAxisRange.X);
}


#if WITH_EDITOR


void UVMM_LocomotionData::PreSave(FObjectPreSaveContext ObjectSaveContext)
{
	Super::PreSave(ObjectSaveContext);
	LocomotionParams.Empty();
}

void UVMM_LocomotionData::PostEditChangeChainProperty(struct FPropertyChangedChainEvent& InPropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(InPropertyChangedEvent);

	// Check the property is valid
	if (!InPropertyChangedEvent.Property)
	{
		return;
	}

	// Get the property name
	const FName thePropertyName = InPropertyChangedEvent.Property->GetFName();

	// Handle event
	if (thePropertyName == GET_MEMBER_NAME_CHECKED(UVMM_LocomotionData, GaitAttributesData))
	{
		if (GaitAttributesData.Num() > 0)
		{
			GaitAttributesData.Last().RandomIndexRange = FIntPoint(GaitAttributesData.Num() - 1);
		}
	}
}
#endif // WITH_EDITOR

#pragma region Moving
const float UVMM_LocomotionData::GetRotationOffsetAlpha(const FGameplayTag& InGait,const ECardinalDirection InDirectionType) const
{
	const float DefaultOffsetAlpha = 1.0f;
	const FLocomotionGaitAttributesData* GaitAttributesDataPtr = GetGaitAttributesData(InGait);
	if (GaitAttributesDataPtr == nullptr)
	{
		return DefaultOffsetAlpha;
	}
	
	for (int Index = 0; Index < GaitAttributesDataPtr->RotationOffsetAlpha.Num() - 1; ++Index)
	{
		if (!GaitAttributesDataPtr->RotationOffsetAlpha.IsValidIndex(Index))
		{
			continue;
		}

		if (GaitAttributesDataPtr[Index].Gait != InGait)
		{
			continue;
		}
		
		return GaitAttributesDataPtr->RotationOffsetAlpha[Index];
	}

	return DefaultOffsetAlpha;
}

UBlendSpace* UVMM_LocomotionData::GetRotationOffsetAsset(const FGameplayTag& InGait, const ECardinalDirection InDirectionType) const
{
	const FLocomotionGaitAttributesData* GaitAttributesDataPtr = GetGaitAttributesData(InGait);
	if (GaitAttributesDataPtr == nullptr)
	{
		return nullptr;
	}
	
	for (int32 Index = 0; Index < GaitAttributesDataPtr->RotationOffsetAnims.Num(); ++Index)
	{
		if (!GaitAttributesDataPtr->RotationOffsetAnims.IsValidIndex(Index))
		{
			continue;
		}

		if (GaitAttributesDataPtr[Index].Gait != InGait)
		{
			continue;
		}
		
		return GaitAttributesDataPtr->RotationOffsetAnims[Index];
	}

	return nullptr;
	
}

UBlendSpace* UVMM_LocomotionData::GetSlopeOffsetAsset(const FGameplayTag& InGait) const
{
	const FLocomotionGaitAttributesData* GaitAttributesDataPtr = GetGaitAttributesData(InGait);
	if (GaitAttributesDataPtr == nullptr)
	{
		return nullptr;
	}
	
	for (int32 Index = 0; Index < GaitAttributesDataPtr->SlopeOffsetAnims.Num(); ++Index)
	{
		if (!GaitAttributesDataPtr->SlopeOffsetAnims.IsValidIndex(Index))
		{
			continue;
		}

		if (GaitAttributesDataPtr[Index].Gait != InGait)
		{
			continue;
		}
		
		return GaitAttributesDataPtr->SlopeOffsetAnims[Index];
	}

	return nullptr;
}
#pragma endregion


#pragma region Pivot

const bool UVMM_LocomotionData::CanResponsePivotStep(const FGameplayTag InGait) const
{
	// Check the global condition
	if (!bResponsePivotStep)
	{
		return false;
	}

	// Check the gait axis is valid
	if (!InGait.IsValid())
	{
		return false;
	}

	// Check the desired gait axis is valid
	const FLocomotionGaitAttributesData* theGaitAttributesData = GetGaitAttributesData(InGait);
	if (theGaitAttributesData == nullptr)
	{
		return true;
	}

	// Return the result
	return theGaitAttributesData->bResponsePivot;
}

#pragma endregion


#pragma region Animation

const FLocomotionGaitAttributeData* UVMM_LocomotionData::GetGaitAttributeData(const uint8& InGaitAxis, const uint8& InLastGaitAxis) const
{
	// Check the attributes data is valid
	/*const FLocomotionGaitAttributesData* theAttributesData = GetGaitAttributesData(InLastGaitAxis);*/
	const FLocomotionGaitAttributesData* theAttributesData = nullptr;
	if (theAttributesData == nullptr)
	{
		return nullptr;
	}

	// Check the last gait to desired gait attributes is valid
	if (!theAttributesData->AttributesData.IsValidIndex(InGaitAxis))
	{
		return nullptr;
	}

	return &theAttributesData->AttributesData[InGaitAxis];
}

const FLocomotionGaitAttributesData* UVMM_LocomotionData::GetGaitAttributesData(const FGameplayTag& InGait) const
{
	if (GaitAttributesData.IsEmpty())
	{
		return nullptr;
	}

	for (int32 Index = 0; Index < GaitAttributesData.Num(); ++Index)
	{
		if (!GaitAttributesData.IsValidIndex(Index))
		{
			continue;
		}

		if (GaitAttributesData[Index].Gait != InGait)
		{
			continue;
		}

		return &GaitAttributesData[Index];
	}

	return nullptr;
}

#pragma endregion


#pragma region Editor
class USkeleton* UVMM_LocomotionData::GetSkeleton(bool& bInvalidSkeletonIsError, const class IPropertyHandle* PropertyHandle)
{
	bInvalidSkeletonIsError = false;

#if WITH_EDITORONLY_DATA
	if (Skeleton)
	{
		return Skeleton;
	}
	else if (PhysicsAsset && PhysicsAsset->GetPreviewMesh())
	{
		return PhysicsAsset->GetPreviewMesh()->GetSkeleton();
	}
#endif // WITH_EDITORONLY_DATA

	// INVALID
	return nullptr;
}

#if WITH_EDITOR

#endif
#pragma endregion
#undef LOCTEXT_NAMESPACE