// Copyright 2021-2022 yeqing. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "VMM_Types.h"
#include "DataRegistryId.h"
#include "Chooser.h"
#include "Chooser/Public/IObjectChooser.h"
#include "Chooser/Public/ChooserFunctionLibrary.h"
#include "ObjectChooser_Asset.h"
#include "OutputStructColumn.h"
#include "EnumColumn.h"
#include "GameplayTagColumn.h"
#include "GameplayTagQueryColumn.h"
#include "MultiEnumColumn.h"

#include "VMM_Library.generated.h"


class ANeonCharacterBase;
/**
 *
 */
UCLASS()
class NEONGAME_API UVMM_Library : public UObject
{
	GENERATED_BODY()

public:

#pragma region Network

	/** Return role name from actor */
	static FString GetRoleName(const AActor* InActor);

	/** Return authority role state from actor */
	static bool IsAuthority(const AActor* InActor);

	/** Return autonomous proxy role state from actor */
	static bool IsAutonomousProxy(const AActor* InActor);

	/** Return simulate proxy role state from actor */
	static bool IsSimulatedProxy(const AActor* InActor);

#pragma endregion

	/**
	 * Simple wait time.
	 * @param	InDeltaSeconds	  Delta time.
	 * @param	InValue	 Accumulate time value.
	 * @param	InWaitTime	 Wait max time
	 * @return  wait state
	 */
	UFUNCTION(BlueprintCallable, Category = "VMM| Library")
	static bool WaitTime(const float& InDeltaSeconds, UPARAM(ref) float &InValue, const float InWaitTime);


	static FString PrintDirectCaller();

#pragma region Data Registry

	/** Return the registry data from data registry id */
	static bool GetRegistryData(const FDataRegistryId& InRegistryId, void* OutData);

#pragma endregion


#pragma region Input Direction

	/**
	 * Convert input direction float value to input direction type
	 * @param	InAngle	  Target angle value
	 * @param	InTolerance	  Tolerance for each angle
	 * @return  Input direction type
	 */
	UFUNCTION(BlueprintPure, Category = "VMM| Library")
	static EInputDirection GetInputDirectionType(const float InAngle, const float InTolerance = 22.5f);

	/** Return the cardinal direction type string */
	UFUNCTION(BlueprintPure, Category = "VMM| Library")
	static FString GetInputDirectionString(const EInputDirection& InDirection);
	
	/** Return Is the input direction valid */
	UFUNCTION(BlueprintPure, Category = "VMM| Library")
	static bool IsInputDirectionValid(const EInputDirection& InDirection);

	UFUNCTION(BlueprintPure, Category = "VMM| Library")
	static EInputDirection ConvertToInputDirection(const EAngleDirection AngleDirection);

#pragma endregion

#pragma region Angle Direction
	/**
	 * Convert angle direction type to angle float value
	 * @param	InAngleDirection	  Target angle direction
	 * @return  Angle direction float value
	 */
	UFUNCTION(BlueprintPure, Category = "VMM| Library")
	static float GetAngleDirectionValue(const EAngleDirection InAngleDirection);

	/** Return the angle direction type string */
	UFUNCTION(BlueprintPure, Category = "VMM| Library")
	static FString GetAngleDirectionString(const EAngleDirection& InDirection);

	/**
	 * Convert angle direction float value to angle direction type
	 * @param	InAngle	  Target angle value
	 * @param	InTolerance	  Tolerance for each angle
	 * @return  Angle direction type
	 */
	UFUNCTION(BlueprintPure, Category = "VMM| Library")
	static EAngleDirection GetAngleDirectionType(const float InAngle, const float InTolerance = 22.5f);

	/**
	 * Convert input direction to angle direction
	 * @param	InInputDirection	  Input direction
	 * @param	InLastInputRotation	  Last input rotation
	 * @return  Cardinal direction type
	 */
	UFUNCTION(BlueprintPure, Category = "VMM| Library")
	static EAngleDirection ConvertToAngleDirection(const EInputDirection& InInputDirection, const FRotator& InLastInputRotation);

#pragma endregion


#pragma region Cardinal Direction

	/** Return the cardinal direction type string */
	UFUNCTION(BlueprintPure, Category = "VMM| Library")
	static FString GetCardinalDirectionString(const ECardinalDirection& InDirection);

	/**
	 * Convert angle direction to cardinal direction
	 * @param	InAngleDirection	  angle direction
	 * @return  Cardinal direction type
	 */
	UFUNCTION(BlueprintPure, Category = "VMM| Library")
	static ECardinalDirection ConvertToCardinalDirection(const EAngleDirection InAngleDirection);

#pragma endregion

	/**
	 * Convert cardinal direction type to rotation additive angle value
	 * @param	InCharacterRotationMode	  Movement rotation mode
	 * @param	InAngleDirection	  Target angle direction
	 * @return  Rotation additive angle value
	 */
	UFUNCTION(BlueprintPure, Category = "VMM| Library")
	static float GetRotationOffsetAngleValue(const ECharacterRotationMode InCharacterRotationMode, const EAngleDirection InAngleDirection);

#pragma region Movement Gait

	static uint8 GetMovementGaitToGaitAxis(EMovementGait InGait);

	UFUNCTION(BlueprintPure, Category = "VMM| Library")
	static FVector GetActorFeetLocation(const AActor* InActor);

#pragma endregion

#pragma region LocomotionStatus

	//static uint8 GetELocomotionStatusFromuint8ToEnum(EMovementGait InGait);


#pragma endregion

#pragma region ChooserTable
public:
	
	/**
	 * 从 ChooserTable 里查找动画并返回对应的参数
	 * 先评估 Chooser，然后根据索引找到具体的参数
	 */
	static const FLocomotionParams* EvaluateChooserLocomotionParams(const UChooserTable* InChooserTable, FChooserFilterParameters& InChooserInputParameters);

	/**
	 * 根据索引获取运动参数（带过滤条件的版本）
	 * 这是给 FLocomotionParams 专用的便捷方法
	 */
	static FORCEINLINE const FLocomotionParams* GetChooserLocomotionParamsByIndex(const UChooserTable* InChooserTable, FChooserFilterParameters& InChooserInputParameters ,const uint16& InIndex)
	{
		// 空指针检查
		if (InChooserTable == nullptr)
		{
			return nullptr;
		}
		
		// 直接转发到查找函数
		return FindChooserLocomotionParamsByIndex(InChooserTable, InChooserInputParameters, InIndex);
	}

	/**
	 * 查找运动参数的核心实现（FLocomotionParams 特化版本）
	 * 会递归遍历整个 ChooserTable 树来找指定索引的参数
	 */
	static const FLocomotionParams* FindChooserLocomotionParamsByIndex(const UChooserTable* InChooserTable, FChooserFilterParameters& InChooserInputParameters ,const uint16& InIndex);


	/**
	 * 通用模板方法：根据索引从 ChooserTable 里递归查找任意类型的参数（带自定义回调）
	 * 
	 * @param InChooserTable 要搜索的 ChooserTable
	 * @param InIndex 目标参数的索引号
	 * @param InMatchCallback 自定义匹配规则回调，返回 true 表示匹配成功
	 *        回调参数：(ChooserTable, 参数指针, 行索引) -> bool
	 * @return 找到的参数指针，没找到就返回 nullptr
	 * 
	 * 使用场景：
	 * - 需要自定义匹配逻辑时用这个版本
	 * - 可以在回调里做额外的数据记录（比如记录表名），运动参数就是这样使用
	 */
	template<typename TParamType>
	static const TParamType* FindChooserParamsByIndex(
		const UChooserTable* InChooserTable,
		const uint16& InIndex,
		TFunctionRef<bool(const UChooserTable*, const TParamType*, int32)> InMatchCallback)
	{
		// 空指针检查
		if (!InChooserTable)
	    {
	        return nullptr;
	    }

		// 根据编译环境选择使用哪个数组
		// - CookedResults: 打包后的数据（运行时用）
		// - ResultsStructs: 编辑器数据（编辑时用）
	    const TArray<FInstancedStruct>* ResultsArray = &InChooserTable->CookedResults;

	#if WITH_EDITORONLY_DATA
	    if (!InChooserTable->IsCookedData())
	    {
	        ResultsArray = &InChooserTable->ResultsStructs;
	    }
	#endif

	    // 空数组检查
	    if (!ResultsArray || ResultsArray->IsEmpty())
	    {
	        return nullptr;
	    }

		// 遍历 ChooserTable 的每一行
	    for (int32 RowIdx = 0; RowIdx < ResultsArray->Num(); ++RowIdx)
	    {
    		// 跳过无效索引
	        if (!ResultsArray->IsValidIndex(RowIdx))
	        {
	            continue;
	        }

    		// 获取当前行的结果结构体
	        const FInstancedStruct& ResultStruct = (*ResultsArray)[RowIdx];
	        if (!ResultStruct.IsValid())
	        {
	            continue;
	        }

    		// 获取结构体类型
	        const UScriptStruct* ScriptStruct = ResultStruct.GetScriptStruct();
	        if (!ScriptStruct)
	        {
	            continue;
	        }

    		// 情况 1：嵌套的 ChooserTable（递归搜索）
	        if (ScriptStruct == FNestedChooser::StaticStruct())
	        {
	            const FNestedChooser* Nested = ResultStruct.GetPtr<FNestedChooser>();
	            if (Nested && Nested->Chooser)
	            {
            		// 递归进入嵌套子表查找
	                if (const TParamType* FoundParam = FindChooserParamsByIndex<TParamType>(Nested->Chooser, InIndex, InMatchCallback))
	                {
	                    return FoundParam;	// 找到了直接返回结果
	                }
	            }
	        }
    		// 情况 2：评估型 ChooserTable（递归搜索）
	        else if (ScriptStruct == FEvaluateChooser::StaticStruct())
	        {
	            const FEvaluateChooser* Eval = ResultStruct.GetPtr<FEvaluateChooser>();
	            if (Eval && Eval->Chooser)
	            {
            		// 递归进入评估表查找
	                if (const TParamType* FoundParam = FindChooserParamsByIndex<TParamType>(Eval->Chooser, InIndex, InMatchCallback))
	                {
	                    return FoundParam;	// 找到了直接返回结果
	                }
	            }
	        }
    		// 情况 3：资源选择器，最终要处理的真正数据在这里
	        else if (ScriptStruct == FAssetChooser::StaticStruct())
	        {
	        	const FAssetChooser* AssetChooser = ResultStruct.GetPtr<FAssetChooser>();
	        	if (!AssetChooser)
	        	{
	        		continue;
	        	}
	        	
	        	// 遍历当前行的所有列，找到输出列
	        	for (const FInstancedStruct& ColumnStruct : InChooserTable->ColumnsStructs)
	        	{
	        		// 只处理输出结构列
	        		const FOutputStructColumn* OutputColumn = ColumnStruct.GetPtr<FOutputStructColumn>();
	        		// 检查当前行索引是否有效
	        		if (!OutputColumn || !OutputColumn->RowValues.IsValidIndex(RowIdx))
	        		{
	        			continue;
	        		}
	        		
	        		// 获取当前行的输出数据 ,尝试转换为目标类型
	        		const FInstancedStruct& OutputRowResult = OutputColumn->GetValueForIndex(RowIdx);
	        		if (const TParamType* Param = OutputRowResult.GetPtr<TParamType>())
	        		{
	        			// 调用自定义回调进行匹配检查
	        			if (InMatchCallback(InChooserTable, Param, RowIdx))
	        			{
	        				return Param;	// 匹配成功，返回参数
	        			}
	        		}
	        	}
	        }
	    }

	    return nullptr;	// 遍历完整个表都没找到
	}
	
	/**
	 * 通用模板方法：根据索引从 ChooserTable 里递归查找任意类型的参数（不带回调的版本, 使用默认逻辑）
	 * 
	 * @param InChooserTable 要搜索的 ChooserTable
	 * @param InIndex 目标参数的索引号
	 * @return 找到的参数指针，没找到就返回 nullptr
	 * 
	 * 使用场景：
	 * - 只需要简单的索引匹配时用这个版本
	 * - 默认会检查：Index 匹配 && (Asset 或 Montage 有效)
	 */
	template<typename TParamType>
	static const TParamType* FindChooserParamsByIndex(
		const UChooserTable* InChooserTable,
		const uint16& InIndex)
	{
		// 调用带回调的版本，使用默认的匹配逻辑
		return FindChooserParamsByIndex<TParamType>(
			InChooserTable,
			InIndex,
			[InIndex](const UChooserTable* Table, const TParamType* Param, int32 RowIdx) -> bool
			{
				// 检查：索引匹配 && (有动画资源 或 有Montage)
				return Param->Index == InIndex && (Param->Asset || Param->Montage);
			}
		);
	}

#if WITH_EDITOR
public:

	// ========== Chooser 辅助函数 ==========
	
	/**
	 * 获取 ChooserTable 的输出参数类型名称（用于蓝图分支判断）
	 * @param InChooserTable 要检查的 ChooserTable
	 * @return 输出类型名称：LocomotionParams / HitAnimPlaybackParams / Unknown
	 * 
	 * 用法示例（蓝图）：
	 * - 获取类型名称
	 * - Branch: 如果 == "LocomotionParams"，调用 BakeChooserOutputLocomotionParams
	 * - Branch: 如果 == "HitAnimPlaybackParams"，调用 BakeHitAnimChooserParams
	 */
	UFUNCTION(BlueprintPure, Category = "VMM| Library | Chooser", meta = (DisplayName = "Get Chooser Output Type Name"))
	static FString GetChooserOutputTypeName(UChooserTable* InChooserTable);

	// Cook Data

	UFUNCTION(BlueprintCallable, Category = "VMM| Library | Chooser")
	static void ForceChooserCookData(UChooserTable* InChooserTable);

	// Bake Chooser Output Locomotion Params
	UFUNCTION(BlueprintCallable, Category = "VMM| Library | Chooser")
	static void BakeChooserOutputLocomotionParams(UChooserTable* InChooserTable ,int32& ParamsNum);

	static void OnBakeChooserOutputLocomotionParams(UChooserTable* InChooserTable ,int32& ParamsNum, FLocomotionParams& InLocomotionParams);

	static void OnCollectColumnFilter(UChooserTable* InChooserTable, int32 InRowIdx, FLocomotionParams& OutLocomotionParams);

	// Sort Chooser Params Index
	UFUNCTION(BlueprintCallable, Category = "VMM| Library | Chooser")
	static void SortChooserParamsIndex(UChooserTable* InChooserTable ,int32 & InIndex, TArray<FLocomotionParams>& InChooserLocomotionParams);

	static void OnSortChooserLocomotionParamsIndex(UChooserTable* InChooserTable ,int32& InIndex, TArray<FLocomotionParams>& InChooserLocomotionParams);

	// Bake Chooser Params Montage Slots Name
	UFUNCTION(BlueprintCallable, Category = "VMM| Library | Chooser")
	static void BakeChooserParamsMontageSlotsName(UChooserTable* InChooserTable, TMap<ELocomotionStatus, int32> InMontageSlotDataIndexMap, TArray<FSkillMontageSlotData> InMontageSlotsData);

	static void OnBakeChooserParamsMontageSlotsName(UChooserTable* InChooserTable, TMap<ELocomotionStatus, int32> InMontageSlotDataIndexMap, TArray<FSkillMontageSlotData> InMontageSlotsData,
	                                                ELocomotionStatus InSelectedLocomotionStatus, FSkillMontageSlotData InSelectedMontageSlotData);
	
	static void AnalyzeJumpMontage(UAnimSequenceBase* JumpAnim, FJumpMotionAnalysis& OutAnalysis);
#endif // WITH_EDITOR
#pragma endregion

#pragma region Animation Speed
	//Get Current Animation Sequence's Average Speed (Before Speed Scaling)
	static float GetCurrentAnimationAverageSpeed(const ANeonCharacterBase* Character);
	
	//Get Current Animation's Speed at current Tick (Consider Speed & DynamicRate & Mesh Scale)  (Before Speed Scaling)
	static float GetCurrentAnimationSpeed(const ANeonCharacterBase* Character);

	static const FAnimNotifyEvent* FindFirstWarpingWindowForWarpTarget(const UAnimSequenceBase* Animation, FName WarpTargetName);

#pragma endregion
	
};

