// Copyright 2021-2022 yeqing. All Rights Reserved.


#include "RootMotion/VMM_Library.h"
#include "DataRegistry.h"
#include "DataRegistrySubsystem.h"
#include "DataRegistrySource.h"
#include "DataRegistrySource_DataTable.h"
#include "GameFramework/Actor.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "GenericPlatform/GenericPlatformStackWalk.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "RootMotion/VMM_CurveLibrary.h"
#include "MotionWarpingComponent.h"
#include "AnimNotifyState_MotionWarping.h"
#include "RootMotionModifier.h"
#include "Animation/AnimSequence.h"
#include "Tools/NeonLogSetting.h"
#include "GameFramework/CharacterMovementComponent.h"

#pragma region Network
FString UVMM_Library::GetRoleName(const AActor* InActor)
{
	// Check the actor is valid
	if (InActor == nullptr)
	{
		return FString();
	}

	// Return current role string
	if (UEnum* theRolePtr = FindObject<UEnum>(nullptr, TEXT("/Script/Engine.ENetRole"), true))
	{
		const ENetRole theRole = InActor->GetLocalRole();
		return theRolePtr->GetNameStringByValue(theRole);
	}

	// INVALID
	return FString();
}

bool UVMM_Library::IsAuthority(const AActor* InActor)
{
	// Check the actor is valid
	if (InActor == nullptr)
	{
		return false;
	}

	// Return the result
	return InActor->GetLocalRole() == ROLE_Authority;
}

bool UVMM_Library::IsAutonomousProxy(const AActor* InActor)
{
	// Check the actor is valid
	if (InActor == nullptr)
	{
		return false;
	}

	// Return the result
	if (InActor->GetLocalRole() == ROLE_AutonomousProxy)
	{
		return true;
	}
	else if (AActor* theOwner = InActor->GetOwner())
	{
		return theOwner->GetLocalRole() == ROLE_AutonomousProxy;
	}

	// INVALID
	return false;
}

bool UVMM_Library::IsSimulatedProxy(const AActor* InActor)
{
	// Check the actor is valid
	if (InActor == nullptr)
	{
		return false;
	}

	// Return the result
	return InActor->GetLocalRole() == ROLE_SimulatedProxy;
}
#pragma endregion

bool UVMM_Library::WaitTime(const float& InDeltaSeconds, float &InValue, const float InWaitTime)
{
	// Check the max wait time is valid
	if (InWaitTime <= 0.f)
	{
		return true;
	}

	// Accumulate wait time
	InValue += InDeltaSeconds;

	// Return the result
	return InValue >= InWaitTime;
}

FString UVMM_Library::PrintDirectCaller()
{
	const int32 MaxDepth = 4;
	const int32 IgnoreCount = 1; // 跳过本函数自身

	ANSICHAR StackTrace[1024] = { 0 };
	FGenericPlatformStackWalk::StackWalkAndDump(StackTrace, sizeof(StackTrace), IgnoreCount);

	FString StackStr = ANSI_TO_TCHAR(StackTrace);
	TArray<FString> Lines;
	StackStr.ParseIntoArrayLines(Lines);

	if (Lines.Num() > 1)
	{
		return Lines[1];
	}
	return FString();
}

#pragma region Data Registry

bool UVMM_Library::GetRegistryData(const FDataRegistryId& InRegistryId, void* OutData)
{
	// Check the data registry subsystem is valid
	UDataRegistrySubsystem* theSubSystem = UDataRegistrySubsystem::Get();
	if (!theSubSystem)
	{
		UE_LOG(LogVirtualMotionMatching, Error, TEXT("UVMM_Library::GetItemRegistryData, Invalid data registry subsystem!"));
		return false;
	}

	// Check the subsystem enable state
	if (!theSubSystem->IsConfigEnabled(true))
	{
		UE_LOG(LogVirtualMotionMatching, Error, TEXT("UVMM_Library::GetItemRegistryData, Disable subsystem config state!"));
		return false;
	}

	// Define the cache data memory
	const uint8* theCacheData = nullptr;

	// Define the cache struct memory
	const UScriptStruct* theCacheStruct = nullptr;

	// Define the cache result
	FDataRegistryCacheGetResult theDataRegistryCacheResult;

	// Define the default result is not found
	EDataRegistrySubsystemGetItemResult OutResult = EDataRegistrySubsystemGetItemResult::NotFound;

	// Find the cached item raw data
	P_NATIVE_BEGIN;
	theDataRegistryCacheResult = theSubSystem->GetCachedItemRaw(theCacheData, theCacheStruct, InRegistryId);

	// Check the cache result data is valid
	if (!theDataRegistryCacheResult)
	{
		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("UVMM_Library::GetItemRegistryData, Invalid data registry cache result: %s"), *InRegistryId.ToString());
		return false;
	}

	// Check the cache struct data is valid
	if (!theCacheStruct)
	{
		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("UVMM_Library::GetItemRegistryData, Invalid data registry cache struct: %s"), *InRegistryId.ToString());
		return false;
	}

	// Check the cache data is valid
	if (!theCacheData)
	{
		UE_LOG(LogVirtualMotionMatching, Warning, TEXT("UVMM_Library::GetItemRegistryData, Invalid data registry cache data: %s"), *InRegistryId.ToString());
		return false;
	}

	// Set the result is found
	OutResult = EDataRegistrySubsystemGetItemResult::Found;

	// Copy the struct data
	theCacheStruct->CopyScriptStruct(OutData, theCacheData);
	P_NATIVE_END;

	return true;
}
#pragma endregion


#pragma region Inpu Direction
EInputDirection UVMM_Library::GetInputDirectionType(const float InAngle, const float InTolerance)
{
	if (FMath::IsWithinInclusive(InAngle, 0.f - InTolerance, 0.f + InTolerance))
	{
		return EInputDirection::Forward;
	}
	else if (InAngle > 0.f)
	{
		if (FMath::IsWithinInclusive(InAngle, 0.f + InTolerance, 45.f + InTolerance))
		{
			return EInputDirection::ForwardRight;
		}
		else if (FMath::IsWithinInclusive(InAngle, 45.f + InTolerance, 90.f + InTolerance))
		{
			return EInputDirection::Right;
		}
		else if (FMath::IsWithinInclusive(InAngle, 90.f + InTolerance, 135.f + InTolerance))
		{
			return EInputDirection::BackwardRight;
		}
	}
	else
	{
		if (FMath::IsWithinInclusive(InAngle, -45.f - InTolerance, 0.f - InTolerance))
		{
			return EInputDirection::ForwardLeft;
		}
		else if (FMath::IsWithinInclusive(InAngle, -90.f - InTolerance, -45.f - InTolerance))
		{
			return EInputDirection::Left;
		}
		else if (FMath::IsWithinInclusive(InAngle, -135.f - InTolerance, -90.f - InTolerance))
		{
			return EInputDirection::BackwardLeft;
		}
	}

	// Return default result
	return EInputDirection::Backward;
}

FString UVMM_Library::GetInputDirectionString(const EInputDirection& InDirection)
{
	// Check the enum is valid
	if (UEnum* theEnumPtr = FindObject<UEnum>(nullptr, TEXT("/Script/VirtualMotionMatching.EInputDirection"), true))
	{
		return theEnumPtr->GetNameStringByValue(int64(InDirection));
	}

	// Invalid result
	return TEXT("INVALID");
}

bool UVMM_Library::IsInputDirectionValid(const EInputDirection& InDirection)
{
	return InDirection!= EInputDirection::MAX;
}

EInputDirection UVMM_Library::ConvertToInputDirection(const EAngleDirection AngleDirection)
{
	switch (AngleDirection)
	{
	case EAngleDirection::ForwardLF:
	case EAngleDirection::ForwardRF:
		return EInputDirection::Forward;
		
	case EAngleDirection::ForwardLeft:
		return EInputDirection::ForwardLeft;
		
	case EAngleDirection::ForwardRight:
		return EInputDirection::ForwardRight;
		
	case EAngleDirection::Left:
		return EInputDirection::Left;
		
	case EAngleDirection::Right:
		return EInputDirection::Right;

	case EAngleDirection::BackwardLeft:
		return EInputDirection::BackwardLeft;
		
	case EAngleDirection::BackwardRight:
		return EInputDirection::BackwardRight;

	case EAngleDirection::BackwardLF:
	case EAngleDirection::BackwardRF:
		return EInputDirection::Backward;
		
	default:
		return EInputDirection::MAX;
	}
}

#pragma endregion


#pragma region Angle Direction
float UVMM_Library::GetAngleDirectionValue(const EAngleDirection InAngleDirection)
{
	switch (InAngleDirection)
	{
	case EAngleDirection::ForwardLF:
		return 0.f;

	case EAngleDirection::ForwardRF:
		return 0.f;

	case EAngleDirection::ForwardLeft:
		return -45.f;

	case EAngleDirection::ForwardRight:
		return 45.f;

	case EAngleDirection::Left:
		return -90.f;

	case EAngleDirection::Right:
		return 90.f;

	case EAngleDirection::BackwardLeft:
		return -135.f;

	case EAngleDirection::BackwardRight:
		return 135.f;

	case EAngleDirection::BackwardLF:
		return -180.f;

	case EAngleDirection::BackwardRF:
		return 180.f;
	}

	// Return default value
	return 0.f;
}


FString UVMM_Library::GetAngleDirectionString(const EAngleDirection& InDirection)
{
	// Check the enum is valid
	if (UEnum* theEnumPtr = FindObject<UEnum>(nullptr, TEXT("/Script/VirtualMotionMatching.EAngleDirection"), true))
	{
		return theEnumPtr->GetNameStringByValue(int64(InDirection));
	}

	// Invalid result
	return TEXT("INVALID");
}

EAngleDirection UVMM_Library::GetAngleDirectionType(const float InAngle, const float InTolerance)
{
	if (FMath::IsWithinInclusive(InAngle, 0.f - InTolerance, 0.f + InTolerance))
	{
		return InAngle > 0.f ? EAngleDirection::ForwardRF : EAngleDirection::ForwardLF;
	}
	else if (InAngle > 0.f)
	{
		if (FMath::IsWithinInclusive(InAngle, 0.f + InTolerance, 45.f + InTolerance))
		{
			return EAngleDirection::ForwardRight;
		}
		else if (FMath::IsWithinInclusive(InAngle, 45.f + InTolerance, 90.f + InTolerance))
		{
			return EAngleDirection::Right;
		}
		else if (FMath::IsWithinInclusive(InAngle, 90.f + InTolerance, 135.f + InTolerance))
		{
			return EAngleDirection::BackwardRight;
		}
	}
	else
	{
		if (FMath::IsWithinInclusive(InAngle, -45.f - InTolerance, 0.f - InTolerance))
		{
			return EAngleDirection::ForwardLeft;
		}
		else if (FMath::IsWithinInclusive(InAngle, -90.f - InTolerance, -45.f - InTolerance))
		{
			return EAngleDirection::Left;
		}
		else if (FMath::IsWithinInclusive(InAngle, -135.f - InTolerance, -90.f - InTolerance))
		{
			return EAngleDirection::BackwardLeft;
		}
	}

	// Return default result
	return InAngle > 0.f ? EAngleDirection::BackwardRF : EAngleDirection::BackwardLF;
}

EAngleDirection UVMM_Library::ConvertToAngleDirection(const EInputDirection& InInputDirection, const FRotator& InLastInputRotation)
{
	switch (InInputDirection)
	{
	case EInputDirection::Forward:
		return InLastInputRotation.Yaw >= 0.f ? EAngleDirection::ForwardRF : EAngleDirection::ForwardLF;

	case EInputDirection::ForwardLeft:
		return EAngleDirection::ForwardLeft;

	case EInputDirection::ForwardRight:
		return EAngleDirection::ForwardRight;

	case EInputDirection::Left:
		return EAngleDirection::Left;

	case EInputDirection::Right:
		return EAngleDirection::Right;

	case EInputDirection::Backward:
		return InLastInputRotation.Yaw >= 0.f ? EAngleDirection::BackwardRF : EAngleDirection::BackwardLF;

	case EInputDirection::BackwardLeft:
		return EAngleDirection::BackwardLeft;

	case EInputDirection::BackwardRight:
		return EAngleDirection::BackwardRight;

	case EInputDirection::MAX:
		return EAngleDirection::MAX;
	}

	// Return default result
	return EAngleDirection(InInputDirection);
}
#pragma endregion


#pragma region Cardinal Direction
FString UVMM_Library::GetCardinalDirectionString(const ECardinalDirection& InDirection)
{
	// Check the enum is valid
	if (UEnum* theEnumPtr = FindObject<UEnum>(nullptr, TEXT("/Script/VirtualMotionMatching.ECardinalDirection"), true))
	{
		return theEnumPtr->GetNameStringByValue(int64(InDirection));
	}

	// Invalid result
	return TEXT("INVALID");
}

ECardinalDirection UVMM_Library::ConvertToCardinalDirection(const EAngleDirection InAngleDirection)
{
	switch (InAngleDirection)
	{
	case EAngleDirection::ForwardLF:
	case EAngleDirection::ForwardRF:
	case EAngleDirection::ForwardLeft:
	case EAngleDirection::ForwardRight:
		return ECardinalDirection::Forward;

	case EAngleDirection::Left:
		return ECardinalDirection::Left;

	case EAngleDirection::Right:
		return ECardinalDirection::Right;

	case EAngleDirection::BackwardLeft:
	case EAngleDirection::BackwardRight:
	case EAngleDirection::BackwardLF:
	case EAngleDirection::BackwardRF:
		return ECardinalDirection::Backward;
	}

	// Return default value
	return ECardinalDirection::MAX;
}
#pragma endregion

float UVMM_Library::GetRotationOffsetAngleValue(const ECharacterRotationMode InCharacterRotationMode, const EAngleDirection InAngleDirection)
{

	switch (InCharacterRotationMode)
	{
	case ECharacterRotationMode::Targeted:
		switch (InAngleDirection)
		{
		case EAngleDirection::ForwardLeft:
			return -45.f;
		case EAngleDirection::ForwardRight:
			return 45.f;

		case EAngleDirection::BackwardLeft:
			return 45.f;
		case EAngleDirection::BackwardRight:
			return -45.f;
		}
		break;

	case ECharacterRotationMode::Pivotal:
		return GetAngleDirectionValue(InAngleDirection);
	}

	// Return default value
	return 0.f;
}

uint8 UVMM_Library::GetMovementGaitToGaitAxis(EMovementGait InGait)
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

FVector UVMM_Library::GetActorFeetLocation(const AActor* InActor)
{
	if (IsValid(InActor))
	{
		if (const ACharacter* Character = Cast<ACharacter>(InActor))
		{
			//const float CapsuleHalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			return Character->GetCharacterMovement()->GetFeetLocation();
		}
		if (InActor->GetRootComponent())
		{
			return InActor->GetRootComponent()->GetComponentLocation() - FVector(0, 0, InActor->GetRootComponent()->Bounds.BoxExtent.Z);
		}
	}

	return FVector::ZeroVector;
}

// 从 ChooserTable 评估并获取运动参数
const FLocomotionParams* UVMM_Library::EvaluateChooserLocomotionParams(const UChooserTable* InChooserTable, FChooserFilterParameters& InChooserInputParameters)
{
	// 空指针检查
	if (InChooserTable == nullptr)
	{
		return nullptr;
	}
	
	// 准备输出参数（用来接收 Chooser 评估结果）
	FLocomotionParams theOutLocomotionParams;

	// 构建 Chooser 评估上下文（把筛选条件和输出结构体传进去）
	FChooserEvaluationContext EvaluationContext;
	EvaluationContext.AddStructParam(InChooserInputParameters);  // 筛选条件
	EvaluationContext.AddStructParam(theOutLocomotionParams);    // 输出结果
	EvaluationContext.AddObjectParam(InChooserInputParameters.Owner);  // Owner 对象

	// 调用 Chooser 评估（找到匹配的动画资源）
	UObject* Result = nullptr;
	UChooserTable::EvaluateChooser(
		EvaluationContext,
		InChooserTable,
		FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda([&Result](UObject* InResult)
		{
			// 如果找到的是动画资源，就停止搜索
			if (InResult && ( InResult->IsA(UAnimationAsset::StaticClass())))
			{
				Result = InResult;
				return FObjectChooserBase::EIteratorStatus::Stop;
			}
			return FObjectChooserBase::EIteratorStatus::Continue;
		})
	);
	
	// 根据评估结果的索引，从表里取出完整的参数数据
	const FLocomotionParams* LocomotionParams = GetChooserLocomotionParamsByIndex(InChooserTable,InChooserInputParameters,theOutLocomotionParams.Index);
	
	return LocomotionParams;
}

// FLocomotionParams 的专用查找函数
const FLocomotionParams* UVMM_Library::FindChooserLocomotionParamsByIndex(const UChooserTable* InChooserTable, FChooserFilterParameters& InChooserInputParameters, const uint16& InIndex)
{
	// 调用通用模板函数，并传入自定义的匹配逻辑
	return FindChooserParamsByIndex<FLocomotionParams>(
		InChooserTable,
		InIndex,
		[&InChooserInputParameters, InIndex](const UChooserTable* Table, const FLocomotionParams* Param, int32 RowIdx) -> bool
		{
			// 检查索引是否匹配 && 检查动画资源是否有效
			if (Param->Index == InIndex && (Param->Asset || Param->Montage))
			{
				// 记录当前 ChooserTable 的名字（用于在VLOG图表中调试）
				InChooserInputParameters.NestedChooserName = *Table->GetName();
				return true;	// 匹配成功返回
			}
			return false;
		}
	);
}

#if WITH_EDITOR

// ========== Chooser 辅助函数 ==========

// 递归辅助函数：深度优先搜索 ChooserTable 树，找到第一个 FOutputStructColumn
static FString FindOutputStructTypeRecursive(UChooserTable* InChooserTable)
{
	if (InChooserTable == nullptr)
	{
		return TEXT("Unknown");
	}

	// 检查当前表的 ColumnsStructs 中是否有 FOutputStructColumn
	for (const FInstancedStruct& ColumnStruct : InChooserTable->ColumnsStructs)
	{
		if (const FOutputStructColumn* OutputColumn = ColumnStruct.GetPtr<FOutputStructColumn>())
		{
			if (OutputColumn->RowValues.Num() > 0)
			{
				const UScriptStruct* OutputStructType = OutputColumn->RowValues[0].GetScriptStruct();
				if (OutputStructType)
				{
					return OutputStructType->GetName();
				}
			}
		}
	}

	// 递归搜索嵌套的 ChooserTable
	for (const FInstancedStruct& ResultStruct : InChooserTable->ResultsStructs)
	{
		if (!ResultStruct.IsValid()) continue;

		const UScriptStruct* ScriptStruct = ResultStruct.GetScriptStruct();

		// 递归搜索 FNestedChooser
		if (ScriptStruct == FNestedChooser::StaticStruct())
		{
			const FNestedChooser* Nested = ResultStruct.GetPtr<FNestedChooser>();
			if (Nested && Nested->Chooser)
			{
				FString TypeName = FindOutputStructTypeRecursive(Nested->Chooser);
				if (TypeName != TEXT("Unknown"))
				{
					return TypeName;
				}
			}
		}
		// 递归搜索 FEvaluateChooser
		else if (ScriptStruct == FEvaluateChooser::StaticStruct())
		{
			const FEvaluateChooser* Eval = ResultStruct.GetPtr<FEvaluateChooser>();
			if (Eval && Eval->Chooser)
			{
				FString TypeName = FindOutputStructTypeRecursive(Eval->Chooser);
				if (TypeName != TEXT("Unknown"))
				{
					return TypeName;
				}
			}
		}
	}

	return TEXT("Unknown");
}

// 主函数：获取 ChooserTable 的输出参数类型名称
FString UVMM_Library::GetChooserOutputTypeName(UChooserTable* InChooserTable)
{
	if (InChooserTable == nullptr)
	{
		NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("[GetChooserOutputTypeName] InChooserTable is nullptr"));
		return TEXT("Unknown");
	}

	// 递归搜索整个 ChooserTable 树，找到第一个 FOutputStructColumn
	FString TypeName = FindOutputStructTypeRecursive(InChooserTable);
	
	if (TypeName != TEXT("Unknown"))
	{
		NEON_UE_LOG(nullptr, LogNeonVMM, Log, TEXT("[GetChooserOutputTypeName] ChooserTable '%s' OutputType: %s"), 
			*GetNameSafe(InChooserTable), *TypeName);
	}
	else
	{
		NEON_UE_LOG(nullptr, LogNeonVMM, Warning, TEXT("[GetChooserOutputTypeName] No FOutputStructColumn found in '%s'"), 
			*GetNameSafe(InChooserTable));
	}
	
	return TypeName;
}

void UVMM_Library::ForceChooserCookData(UChooserTable* InChooserTable)
{
	if (InChooserTable == nullptr)
	{
		return;
	}
	
	InChooserTable->CookData();
	UE_LOG(LogVirtualMotionMatching, Log, TEXT("  Chooser Table : %s Has Cooked. CookedResults Num Is %d."), *GetNameSafe(InChooserTable), InChooserTable->CookedResults.Num());
}

void UVMM_Library::BakeChooserOutputLocomotionParams(UChooserTable* InChooserTable, int32& ParamsNum)
{
	if (InChooserTable == nullptr)
	{
		return;
	}
	
	ParamsNum = 0;
	FLocomotionParams LocomotionParams;
	OnBakeChooserOutputLocomotionParams(InChooserTable ,ParamsNum,LocomotionParams);

	// InChooserTable->CookData();
	InChooserTable->PostEditChange();
	InChooserTable->MarkPackageDirty();
	
}

void UVMM_Library::OnBakeChooserOutputLocomotionParams(UChooserTable* InChooserTable, int32& ParamsNum, FLocomotionParams& InLocomotionParams)
{
	if (InChooserTable == nullptr)
	{
		return;
	}
	// 目前需要清除CookData的数据
	if (InChooserTable->IsCookedData())
	{
		InChooserTable->CookedResults.Empty();
	}

	int32 RowCount = InChooserTable->ResultsStructs.Num();
	for (int32 RowIdx = 0; RowIdx < RowCount; ++RowIdx)
	{
		const FInstancedStruct& ResultStruct = InChooserTable->ResultsStructs[RowIdx];
		if (!ResultStruct.IsValid())
			continue;
		// 收集当前表格的列条件数据
		OnCollectColumnFilter(InChooserTable, RowIdx, InLocomotionParams);

		const UScriptStruct* ScriptStruct = ResultStruct.GetScriptStruct();

		if (ScriptStruct == FNestedChooser::StaticStruct())
		{
			const FNestedChooser* Nested = ResultStruct.GetPtr<FNestedChooser>();
			if (Nested && Nested->Chooser)
			{
				// 进入嵌套表
				OnBakeChooserOutputLocomotionParams(Nested->Chooser, ParamsNum, InLocomotionParams);
			}
		}
		else if (ScriptStruct == FEvaluateChooser::StaticStruct())
		{
			const FEvaluateChooser* Eval = ResultStruct.GetPtr<FEvaluateChooser>();
			if (Eval && Eval->Chooser)
			{
				OnBakeChooserOutputLocomotionParams(Eval->Chooser, ParamsNum, InLocomotionParams);
			}
		}
		else if (ScriptStruct == FAssetChooser::StaticStruct())
		{
			const FAssetChooser* AssetChooser = ResultStruct.GetPtr<FAssetChooser>();
			if (AssetChooser)
			{
				FLocomotionParams TempLocoParams = InLocomotionParams;
				// 查找同一行的所有列，找到FVMMChooserOutputParameters
				for (FInstancedStruct& ColumnStruct : InChooserTable->ColumnsStructs)
				{

					//获取Query类型
					if (FGameplayTagQueryColumn* QueryColumnType = ColumnStruct.GetMutablePtr<FGameplayTagQueryColumn>())
					{
						//@FZJ:有GameplayQuery的时候说明有可能有emotion的情况，group1的时候为false
						if (QueryColumnType)
						{
							FGameplayTagQuery& Query = QueryColumnType->RowValues[RowIdx];
							{
								FGameplayTagQueryExpression Expression;
								Query.GetQueryExpr(Expression);
								if (Expression.ExprType == EGameplayTagQueryExprType::AnyTagsMatch &&
									Query.GetGameplayTagArray().Contains(UNeonGameplayGlobalGameSetting::GetLocomotionDefaultEmotionTag()))
								{
									TempLocoParams.bLooping = false;
								}

								if (Query.IsEmpty())
								{
									Query.Build(
											FGameplayTagQueryExpression()
											.NoExprMatch()
									);
								}

							}
						}
					}

					if (FOutputStructColumn* theOutputStructColumn = ColumnStruct.GetMutablePtr<FOutputStructColumn>())
					{
						FLocomotionParams* LocomotionParams = theOutputStructColumn->GetValueForIndex(RowIdx).GetMutablePtr<FLocomotionParams>();

						// 检查是否有效
						if (LocomotionParams == nullptr)
						{
							continue;
						}

						if (AssetChooser->Asset == nullptr)
						{
							LocomotionParams->Index = -1;
							continue;
						}

						if (UAnimSequenceBase* ASB = Cast<UAnimSequenceBase>(AssetChooser->Asset))
						{
							LocomotionParams->Asset = ASB;

							// 只有当 LocomotionStatus 为 JUMPSTART 时才处理跳跃参数
							if (TempLocoParams.LocomotionStatus == ELocomotionStatus::JUMPSTART)
							{
								// 保存现有的 JumpParam（如果存在）
								FLocomotionJumpParam ExistingJumpParam;
								bool bExistingJumpParamFound = false;
								float ExistingAnimLength = 0.0f;

								// 查找并移除现有的跳跃参数，同时保存它
								for (int32 i = LocomotionParams->CustomParams.Num() - 1; i >= 0; --i)
								{
									if (FLocomotionCustomParamBase* BaseParam = LocomotionParams->CustomParams[i].GetMutablePtr<FLocomotionCustomParamBase>())
									{
										if (BaseParam->ParamType == ELocomotionParamType::Jump)
										{
											if (FLocomotionJumpParam* JumpParam = LocomotionParams->CustomParams[i].GetMutablePtr<FLocomotionJumpParam>())
											{
												ExistingJumpParam = *JumpParam;
												bExistingJumpParamFound = true;
												ExistingAnimLength = JumpParam->JumpAnalysis.FallingEndTime;
											}
											LocomotionParams->CustomParams.RemoveAt(i);
											break;
										}
									}
								}

								// 检查动画长度是否发生变化
								float NewAnimLength = ASB->GetPlayLength();
								bool bAnimLengthChanged = !FMath::IsNearlyEqual(NewAnimLength, ExistingAnimLength, 0.01f);

								// 如果没有现有数据或动画长度发生变化，则进行bake
								if (!bExistingJumpParamFound || bAnimLengthChanged)
								{
									FJumpMotionAnalysis JumpAnalysis;
									AnalyzeJumpMontage(ASB, JumpAnalysis);

									if (JumpAnalysis.PreLaunchEndTime >= 0.f &&
										JumpAnalysis.LaunchEndTime > JumpAnalysis.PreLaunchEndTime &&
										JumpAnalysis.FallingEndTime > JumpAnalysis.LaunchEndTime)
									{
										FLocomotionJumpParam NewJumpParam;
										NewJumpParam.JumpAnalysis = JumpAnalysis;

										// 如果存在现有的 JumpParam，保留其 PredictFallingTime


										LocomotionParams->CustomParams.Add(FInstancedStruct::Make(NewJumpParam));
										++ParamsNum;

										NEON_UE_LOG(nullptr, LogNeonVMM, Log, TEXT("Baked jump data for %s: Pre=%.3f, Launch=%.3f, Fall=%.3f"),
										       *GetNameSafe(ASB),
										       JumpAnalysis.PreLaunchEndTime,
										       JumpAnalysis.LaunchEndTime,
										       JumpAnalysis.FallingEndTime);
									}
									else
									{
										NEON_UE_LOG(nullptr, LogNeonVMM, Error, TEXT("Invalid jump analysis for %s: Pre=%.3f, Launch=%.3f, Fall=%.3f"),
										       *GetNameSafe(ASB),
										       JumpAnalysis.PreLaunchEndTime,
										       JumpAnalysis.LaunchEndTime,
										       JumpAnalysis.FallingEndTime);
									}
								}
								else
								{
									// 如果动画长度没有变化，保留原有数据
									LocomotionParams->CustomParams.Add(FInstancedStruct::Make(ExistingJumpParam));
									++ParamsNum;
									NEON_UE_LOG(nullptr, LogNeonVMM, Log, TEXT("Kept existing jump data for %s as animation length did not change."), *GetNameSafe(ASB));
								}
							}
							// 如果不是 JUMPSTART，则清除所有跳跃相关参数
							else
							{
								LocomotionParams->CustomParams.RemoveAll([](const FInstancedStruct& Param)
								{
									if (const FLocomotionCustomParamBase* BaseParam = Param.GetPtr<FLocomotionCustomParamBase>())
									{
										return BaseParam->ParamType == ELocomotionParamType::Jump;
									}
									return false;
								});
							}
						}
						else if (UAnimMontage* AM = Cast<UAnimMontage>(AssetChooser->Asset))
						{
							LocomotionParams->Montage = AM;
						}

						// 设置输出结构体的参数
						// 转换为uint16使用, 需要限制值在uint16的范围内（0~65535）
						LocomotionParams->Index = static_cast<uint16>(ParamsNum);
						LocomotionParams->LocomotionStatus = TempLocoParams.LocomotionStatus;
						LocomotionParams->SyncGroup.GroupName = TempLocoParams.SyncGroup.GroupName;
						LocomotionParams->bLooping = TempLocoParams.bLooping;

						++ParamsNum;

						// 如果当前是最终子表，已经遍历完所有行，那么初始化缓存的结构体引用
						if (RowIdx + 1 >= RowCount)
						{
							InLocomotionParams = FLocomotionParams();
						}
					}
				}
			}
		}
	}
}

void UVMM_Library::OnCollectColumnFilter(UChooserTable* InChooserTable, int32 InRowIdx, FLocomotionParams& OutLocomotionParams)
{
	if (InChooserTable == nullptr)
	{
		return;
	}
	// 查找同一行的所有列
	for (const FInstancedStruct& ColumnStruct : InChooserTable->ColumnsStructs)
	{
		// 获取枚举类型
		if (const FEnumColumn* EnumColumnType = ColumnStruct.GetPtr<FEnumColumn>())
		{
			// 获取ELocomotionStatus类型 
			//@TODO:这个地方设置有风险，如果引用往外引用传参，会导致后一列使用前一列的数据
			if (StaticEnum<ELocomotionStatus>() == EnumColumnType->GetEnum())
			{
				uint8 Value = EnumColumnType->RowValues[InRowIdx].Value;
				ELocomotionStatus LocomotionStatus = static_cast<ELocomotionStatus>(EnumColumnType->RowValues[InRowIdx].Value);
				OutLocomotionParams.LocomotionStatus = LocomotionStatus;

				// Set Group Name
				if (LocomotionStatus == ELocomotionStatus::MOVING)
				{
					OutLocomotionParams.SyncGroup.GroupName = "Moving";
				}
				else
				{
					OutLocomotionParams.SyncGroup.GroupName = "None";
				}

				// Set bLooping
				
				{
					if ((LocomotionStatus == ELocomotionStatus::MOVING) || LocomotionStatus == ELocomotionStatus::JUMPFALLING)
					{
						OutLocomotionParams.bLooping = true;
					}
					else
					{
						OutLocomotionParams.bLooping = false;
					}
				}
				
				continue;
			}
		}

		// 获取游戏标签类型
		if (const FGameplayTagColumn* GameplayTagType = ColumnStruct.GetPtr<FGameplayTagColumn>())
		{
			FGameplayTagContainer GameplayTag = GameplayTagType->RowValues[InRowIdx];
		}
	}
}

void UVMM_Library::SortChooserParamsIndex(UChooserTable* InChooserTable ,int32 & InIndex, TArray<FLocomotionParams>& InChooserLocomotionParams)
{
	if (InChooserTable == nullptr)
	{
		return;
	}
	
	InIndex = 0;
	InChooserLocomotionParams.Reset();
	OnSortChooserLocomotionParamsIndex(InChooserTable ,InIndex,InChooserLocomotionParams);
	
	InChooserTable->PostEditChange();
	InChooserTable->MarkPackageDirty();
	//InChooserTable->CookData();
}

void UVMM_Library::OnSortChooserLocomotionParamsIndex(UChooserTable* InChooserTable ,int32& InIndex, TArray<FLocomotionParams>& InChooserLocomotionParams)
{
	if (!InChooserTable) return;

	int32 RowCount = InChooserTable->ResultsStructs.Num();
	for (int32 RowIdx = 0; RowIdx < RowCount; ++RowIdx)
	{
		const FInstancedStruct& ResultStruct = InChooserTable->ResultsStructs[RowIdx];
		if (!ResultStruct.IsValid())
			continue;

		const UScriptStruct* ScriptStruct = ResultStruct.GetScriptStruct();

		if (ScriptStruct == FNestedChooser::StaticStruct())
		{
			const FNestedChooser* Nested = ResultStruct.GetPtr<FNestedChooser>();
			if (Nested && Nested->Chooser)
			{
				OnSortChooserLocomotionParamsIndex(Nested->Chooser, InIndex,InChooserLocomotionParams);
			}
		}
		else if (ScriptStruct == FEvaluateChooser::StaticStruct())
		{
			const FEvaluateChooser* Eval = ResultStruct.GetPtr<FEvaluateChooser>();
			if (Eval && Eval->Chooser)
			{
				OnSortChooserLocomotionParamsIndex(Eval->Chooser, InIndex,InChooserLocomotionParams);
			}
		}
		else if (ScriptStruct == FAssetChooser::StaticStruct())
		{
			const FAssetChooser* AssetChooser = ResultStruct.GetPtr<FAssetChooser>();

			if (AssetChooser && AssetChooser->Asset)
			{
				// 查找同一行的所有列，找到FVMMChooserOutputParameters
				for (FInstancedStruct& ColumnStruct : InChooserTable->ColumnsStructs)
				{
					if (FOutputStructColumn* theOutputStructColumn = ColumnStruct.GetMutablePtr<FOutputStructColumn>())
					{
						FInstancedStruct& theOutputStructRowResult = theOutputStructColumn->GetValueForIndex(RowIdx);

						FLocomotionParams* LocomotionParams = theOutputStructRowResult.GetMutablePtr<FLocomotionParams>();

						if (LocomotionParams)
						{
							if (UAnimSequenceBase* ASB = Cast<UAnimSequenceBase>(AssetChooser->Asset))
							{
								LocomotionParams->Asset = ASB;
							}

							if (UAnimMontage* AM = Cast<UAnimMontage>(AssetChooser->Asset))
							{
								LocomotionParams->Montage = AM;
							}

							// 转换为uint16使用, 需要限制值在uint16的范围内（0~65535）
							LocomotionParams->Index = static_cast<uint16>(InIndex);

							FLocomotionParams OutputParameters;
							FLocomotionParams::StaticStruct()->CopyScriptStruct(&OutputParameters, theOutputStructRowResult.GetMemory());

							InChooserLocomotionParams.Add(OutputParameters);
							++InIndex;
						}						
					}
				}
			}				
		}
		// 其他类型可按需扩展
	}
}


void UVMM_Library::BakeChooserParamsMontageSlotsName(UChooserTable* InChooserTable,TMap<ELocomotionStatus, int32> InMontageSlotDataIndexMap, TArray<FSkillMontageSlotData> InMontageSlotsData)
{
	if (InChooserTable == nullptr)
	{
		return;
	}
	
	OnBakeChooserParamsMontageSlotsName(InChooserTable,InMontageSlotDataIndexMap,InMontageSlotsData,ELocomotionStatus::MAX,FSkillMontageSlotData());
	// InChooserTable->CookData();
	InChooserTable->PostEditChange();
	InChooserTable->MarkPackageDirty();
	
}

void UVMM_Library::OnBakeChooserParamsMontageSlotsName(UChooserTable* InChooserTable, TMap<ELocomotionStatus, int32> InMontageSlotDataIndexMap, TArray<FSkillMontageSlotData> InMontageSlotsData, ELocomotionStatus InSelectedLocomotionStatus, FSkillMontageSlotData InSelectedMontageSlotData)
{
	if (InChooserTable == nullptr || InMontageSlotDataIndexMap.IsEmpty() || InMontageSlotsData.Num() == 0)
	{
		return;
	}

	int32 RowCount = InChooserTable->ResultsStructs.Num();
	for (int32 RowIdx = 0; RowIdx < RowCount; ++RowIdx)
	{
		const FInstancedStruct& ResultStruct = InChooserTable->ResultsStructs[RowIdx];
		if (!ResultStruct.IsValid())
			continue;

		const UScriptStruct* ScriptStruct = ResultStruct.GetScriptStruct();

		if (ScriptStruct == FNestedChooser::StaticStruct())
		{
			const FNestedChooser* Nested = ResultStruct.GetPtr<FNestedChooser>();
			if (Nested && Nested->Chooser)
			{
				// Cache Locomotion Status
				// 查找同一行的所有列，找到FEnumColumn，并转换成ELocomotionStatus；然后根据该类型查询对应的SlotNames
				for (const FInstancedStruct& ColumnStruct : InChooserTable->ColumnsStructs)
				{
					
					const FEnumColumn* theEnumColumn = ColumnStruct.GetPtr<FEnumColumn>();
					
					if (theEnumColumn && StaticEnum<ELocomotionStatus>() == theEnumColumn->GetEnum())
					{
						InSelectedLocomotionStatus = static_cast<ELocomotionStatus>(theEnumColumn->RowValues[RowIdx].Value);
						
						const int32* DataIndex = InMontageSlotDataIndexMap.Find(InSelectedLocomotionStatus);

						InSelectedMontageSlotData.SlotsName.Reset();
						if (DataIndex != nullptr &&	InMontageSlotsData.IsValidIndex(0) &&	InMontageSlotsData[0].SlotsName.Num() > 0)
						{
							InSelectedMontageSlotData.SlotsName.AddUnique(InMontageSlotsData[0].SlotsName[*DataIndex]);
						}
						else
						{
							InSelectedMontageSlotData.SlotsName.AddUnique(InMontageSlotsData[0].SlotsName[0]);
						}
					}
				}
				
				OnBakeChooserParamsMontageSlotsName(Nested->Chooser,InMontageSlotDataIndexMap,InMontageSlotsData,InSelectedLocomotionStatus,InSelectedMontageSlotData);
			}
		}
		else if (ScriptStruct == FEvaluateChooser::StaticStruct())
		{
			const FEvaluateChooser* Eval = ResultStruct.GetPtr<FEvaluateChooser>();
			if (Eval && Eval->Chooser)
			{
				OnBakeChooserParamsMontageSlotsName(Eval->Chooser,InMontageSlotDataIndexMap,InMontageSlotsData,InSelectedLocomotionStatus,InSelectedMontageSlotData);
			}
		}
		else if (ScriptStruct == FAssetChooser::StaticStruct())
		{
			const FAssetChooser* AssetChooser = ResultStruct.GetPtr<FAssetChooser>();
			if (AssetChooser && AssetChooser->Asset)
			{
				// 查找同一行的所有列，找到FVMMChooserOutputParameters
				for (FInstancedStruct& ColumnStruct : InChooserTable->ColumnsStructs)
				{
					
					const FEnumColumn* theEnumColumn = ColumnStruct.GetPtr<FEnumColumn>();
					
					if (theEnumColumn && StaticEnum<ELocomotionStatus>() == theEnumColumn->GetEnum())
					{
						InSelectedLocomotionStatus = static_cast<ELocomotionStatus>(theEnumColumn->RowValues[RowIdx].Value);
						
						const int32* DataIndex = InMontageSlotDataIndexMap.Find(InSelectedLocomotionStatus);

						InSelectedMontageSlotData.SlotsName.Reset();
						if (DataIndex != nullptr &&	InMontageSlotsData.IsValidIndex(0) &&	InMontageSlotsData[0].SlotsName.Num() > 0)
						{
							InSelectedMontageSlotData.SlotsName.AddUnique(InMontageSlotsData[0].SlotsName[*DataIndex]);
						}
						else
						{
							InSelectedMontageSlotData.SlotsName.AddUnique(InMontageSlotsData[0].SlotsName[0]);
						}
					}
					
					if (FOutputStructColumn* theOutputStructColumn = ColumnStruct.GetMutablePtr<FOutputStructColumn>())
					{
						FInstancedStruct& theOutputStructRowResult = theOutputStructColumn->GetValueForIndex(RowIdx);

						FLocomotionParams* theLocomotionParams = theOutputStructRowResult.GetMutablePtr<FLocomotionParams>();

						theLocomotionParams->MontageSlotsName = InSelectedMontageSlotData.SlotsName;
					}
				}
			}				
		}
		// 其他类型可按需扩展
	}
}

void UVMM_Library::AnalyzeJumpMontage(UAnimSequenceBase* JumpAnim, FJumpMotionAnalysis& OutAnalysis)
{
    if (!JumpAnim)
        return;

    const float Duration = JumpAnim->GetPlayLength();
    const float SampleRate = 0.01f;
    OutAnalysis.TotalDuration = Duration;

    FAnimExtractContext Context;
    bool bFoundPreLaunch = false;
    bool bFoundLaunch = false;

    float AccumulatedZ = 0.f;
    float LastAccumulatedZ = 0.f;

    TArray<float> TimeSamples;
    TArray<float> ZSamples;

    // 采样根运动Z增量，累计并记录时间点
    for (float Time = 0.0f; Time <= Duration; Time += SampleRate)
    {
        float NextTime = FMath::Min(Time + SampleRate, Duration);
        FTransform RootMotion = JumpAnim->ExtractRootMotionFromRange(Time, NextTime, Context);

        float DeltaZ = RootMotion.GetTranslation().Z;
        AccumulatedZ += DeltaZ;
    	// NEON_UE_LOG(this, LogNeonVMM, Log, TEXT("[%s] Sample Time: %.3f, DeltaZ: %.5f, AccumulatedZ: %.5f"), *JumpAnim->GetName(), Time, DeltaZ, AccumulatedZ);
        // 预起跳结束判定：累计Z超过一定阈值
        if (!bFoundPreLaunch && AccumulatedZ > 0.1f)
        {
            OutAnalysis.PreLaunchEndTime = Time;
            bFoundPreLaunch = true;
        }

        // 起跳结束判定：累计Z开始下降(小于前一帧累计Z0.005)
        if (bFoundPreLaunch && !bFoundLaunch)
        {
            if (AccumulatedZ < LastAccumulatedZ - 0.005f)
            {
                OutAnalysis.LaunchEndTime = Time;
                bFoundLaunch = true;
            }
        }

        TimeSamples.Add(Time);
        ZSamples.Add(AccumulatedZ);

        LastAccumulatedZ = AccumulatedZ;
    }

    if (!bFoundPreLaunch)
        OutAnalysis.PreLaunchEndTime = 0.f;
    if (!bFoundLaunch)
        OutAnalysis.LaunchEndTime = OutAnalysis.PreLaunchEndTime;

    // 找累计Z最高点及索引 (跳跃最高点)
    float MaxZ = -TNumericLimits<float>::Max();
    int32 MaxZIndex = 0;

    // 找累计Z最低点及索引 (默认落地最低点)
    float MinZ = TNumericLimits<float>::Max();
    int32 MinZIndex = 0;

    for (int32 i = 0; i < ZSamples.Num(); ++i)
    {
        if (ZSamples[i] > MaxZ)
        {
            MaxZ = ZSamples[i];
            MaxZIndex = i;
        }
        if (ZSamples[i] < MinZ)
        {
            MinZ = ZSamples[i];
            MinZIndex = i;
        }
    }

    // 从最高点开始向后找第一个接近最低点的“稳定落地时间”
    float StableLandingTime = Duration;
    const float Threshold = 1.f; // 1cm浮动阈值

    for (int32 i = MaxZIndex; i < ZSamples.Num(); ++i)
    {
        if (ZSamples[i] <= MinZ + Threshold)
        {
            StableLandingTime = TimeSamples[i];
            break;
        }
    }

    // 确保落地时间晚于起跳结束时间，否则取动画末尾时间
    if (StableLandingTime > OutAnalysis.LaunchEndTime)
    {
        OutAnalysis.FallingEndTime = StableLandingTime;
    }
    else
    {
        OutAnalysis.FallingEndTime = Duration;
    }

    if (FMath::Abs(OutAnalysis.FallingEndTime - OutAnalysis.TotalDuration) < 0.25f)
    {
    	OutAnalysis.FallingEndTime = OutAnalysis.TotalDuration - 0.25f;
    }
	
    // 输出方便调试的日志
    NEON_UE_LOG(nullptr, LogNeonVMM, Log,
        TEXT("Jump Animation Analysis - Asset: %s, PreLaunch: %.3f, Launch: %.3f, Falling: %.3f, Total: %.3f"),
        *JumpAnim->GetName(),
        OutAnalysis.PreLaunchEndTime,
        OutAnalysis.LaunchEndTime,
        OutAnalysis.FallingEndTime,
        OutAnalysis.TotalDuration);

    // 确保数据有效
    ensureMsgf(OutAnalysis.PreLaunchEndTime >= 0.f && OutAnalysis.PreLaunchEndTime <= Duration,
        TEXT("PreLaunchEndTime (%.3f) out of range [0, %.3f]"),
        OutAnalysis.PreLaunchEndTime, Duration);
    ensureMsgf(OutAnalysis.LaunchEndTime >= OutAnalysis.PreLaunchEndTime && OutAnalysis.LaunchEndTime <= Duration,
        TEXT("LaunchEndTime (%.3f) out of range [%.3f, %.3f]"),
        OutAnalysis.LaunchEndTime, OutAnalysis.PreLaunchEndTime, Duration);
    ensureMsgf(OutAnalysis.FallingEndTime >= OutAnalysis.LaunchEndTime && OutAnalysis.FallingEndTime <= Duration,
        TEXT("FallingEndTime (%.3f) out of range [%.3f, %.3f]"),
        OutAnalysis.FallingEndTime, OutAnalysis.LaunchEndTime, Duration);
}

#endif // WITH_EDITOR

#pragma region Animation Speed Extraction
float UVMM_Library::GetCurrentAnimationAverageSpeed(const ANeonCharacterBase* Character)
{
	if (!Character)
	{
		return 0.0f;
	}
	USkeletalMeshComponent* MeshComp = Character->GetMesh();
	if (!MeshComp)
	{
		return 0.0f;
	}
	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (!AnimInstance)
	{
		return 0.0f;
	}
	UAnimMontage* CurrentMontage = AnimInstance->GetCurrentActiveMontage();
	if (!CurrentMontage)
	{
		return 0.0f;
	}
	const float MontageLength = CurrentMontage->GetPlayLength();
	if (MontageLength <= 0.0f)
	{
		return 0.0f;
	}
	// 提取 RootMotion 位移 (原始数据)
	FAnimExtractContext ExtractContext;
	ExtractContext.bExtractRootMotion = true;
	FTransform RootMotionTransform = CurrentMontage->ExtractRootMotionFromTrackRange(0.0f, MontageLength, ExtractContext);

	const FVector Translation = RootMotionTransform.GetTranslation();
	const float TotalDistance = Translation.Size2D();
	const float RawSpeed = TotalDistance / MontageLength;

	// 应用 Mesh 缩放
	const FVector MeshScale = MeshComp->GetComponentScale();
	const float MeshScaleXY = FMath::Max(MeshScale.X, MeshScale.Y);
	float AdjustedSpeed = RawSpeed * MeshScaleXY;

	// 应用 DynamicRate 曲线平均值
	float AvgDynamicRate = 1.0f;
	bool bHasCurve = false;
	static FName DynamicRateCurveName = FName("DynamicRate");
	constexpr int32 SampleCount = 10;

	float CurveSum = 0.0f;
	int32 ValidSamples = 0;

	for (int32 i = 0; i < SampleCount; ++i)
	{
		const float SampleTime = (MontageLength / SampleCount) * i;
		const float CurveValue = UVMM_CurveLibrary::GetCurveValueFromMontage(CurrentMontage, DynamicRateCurveName, SampleTime, bHasCurve);
		if (bHasCurve)
		{
			CurveSum += CurveValue;
			ValidSamples++;
		}
	}
	if (ValidSamples > 0)
	{
		AvgDynamicRate = CurveSum / ValidSamples;
		AdjustedSpeed *= AvgDynamicRate;
	}
	return AdjustedSpeed > 0.0f ? AdjustedSpeed : 0.0f;
}

float UVMM_Library::GetCurrentAnimationSpeed(const ANeonCharacterBase* Character)
{
	if (!Character)
	{
		return 0.0f;
	}
	USkeletalMeshComponent* MeshComp = Character->GetMesh();
	if (!MeshComp)
	{
		return 0.0f;
	}
	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (!AnimInstance)
	{
		return 0.0f;
	}
	UAnimMontage* CurrentMontage = AnimInstance->GetCurrentActiveMontage();
	if (!CurrentMontage)
	{
		return 0.0f;
	}

	// Get current animation position
	const float CurrentPosition = AnimInstance->Montage_GetPosition(CurrentMontage);
	const float MontageLength = CurrentMontage->GetPlayLength();

	float BaseSpeed = 0.0f;

	// Method 1: Check if Speed curve exists and use it
	bool bHasSpeedCurve = false;
	static FName SpeedCurveName = FName("Speed");
	BaseSpeed = UVMM_CurveLibrary::GetCurveValueFromMontage(CurrentMontage, SpeedCurveName, CurrentPosition, bHasSpeedCurve);

	// Method 2: If Speed curve doesn't exist, calculate from RootMotion displacement
	if (!bHasSpeedCurve)
	{
		// Define sampling window size (in seconds) for calculating instantaneous speed
		constexpr float SampleWindow = 0.033f; // Approximately 1 frame at 30fps
		constexpr float HalfWindow = SampleWindow * 0.5f;

		// Calculate sampling range, ensuring it doesn't exceed animation bounds
		const float StartTime = FMath::Max(0.0f, CurrentPosition - HalfWindow);
		const float EndTime = FMath::Min(MontageLength, CurrentPosition + HalfWindow);
		const float ActualWindow = EndTime - StartTime;

		if (ActualWindow > KINDA_SMALL_NUMBER)
		{
			// Extract RootMotion from the sampling window using engine API
			FAnimExtractContext ExtractContext;
			ExtractContext.bExtractRootMotion = true;
			FTransform RootMotionTransform = CurrentMontage->ExtractRootMotionFromTrackRange(StartTime, EndTime, ExtractContext);

			// Calculate speed from displacement
			const FVector Translation = RootMotionTransform.GetTranslation();
			const float Distance = Translation.Size2D();
			BaseSpeed = Distance / ActualWindow;
		}
	}

	// Apply DynamicRate curve if it exists
	float FinalSpeed = BaseSpeed;
	bool bHasDynamicRateCurve = false;
	static FName DynamicRateCurveName = FName("DynamicRate");
	const float DynamicRate = UVMM_CurveLibrary::GetCurveValueFromMontage(CurrentMontage, DynamicRateCurveName, CurrentPosition, bHasDynamicRateCurve);

	if (bHasDynamicRateCurve && DynamicRate > KINDA_SMALL_NUMBER)
	{
		FinalSpeed *= DynamicRate;
	}

	// Apply Mesh Scale
	const FVector MeshScale = MeshComp->GetComponentScale();
	const float MeshScaleXY = FMath::Max(MeshScale.X, MeshScale.Y);
	FinalSpeed *= MeshScaleXY;

	return FinalSpeed > 0.0f ? FinalSpeed : 0.0f;
}

const FAnimNotifyEvent* UVMM_Library::FindFirstWarpingWindowForWarpTarget(const UAnimSequenceBase* Animation, FName WarpTargetName)
{
	if (Animation)
	{
		return Animation->Notifies.FindByPredicate([WarpTargetName](const FAnimNotifyEvent& NotifyEvent)
		{
			if (const UAnimNotifyState_MotionWarping* Notify = Cast<UAnimNotifyState_MotionWarping>(NotifyEvent.NotifyStateClass))
			{
				if (const URootMotionModifier_Warp* Modifier = Cast<URootMotionModifier_Warp>(Notify->RootMotionModifier))
				{
					if (Modifier->WarpTargetName == WarpTargetName)
					{
						return true;
					}
				}
			}

			return false;
		});
	}

	return nullptr;
	
}

#pragma endregion

