#pragma once
#include "CoreMinimal.h"
#include "AkAudioEvent.h"
#include "Engine/DataTable.h"
#include "Misc/DataValidation.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "GameplayTagContainer.h"
#include "DataTableRowArrayHandle.h"
#include "GameplayTagsManager.h"
#include "Engine/DataAsset.h"
#include "TaskStateTreeType.generated.h"

UENUM(BlueprintType)
enum class ETaskItemState : uint8
{
	State1 UMETA(DisplayName = "状态1"),
	State2 UMETA(DisplayName = "状态2"),
	State3 UMETA(DisplayName = "状态3"),
	State4 UMETA(DisplayName = "状态4"),
	State5 UMETA(DisplayName = "状态5"),
	State6 UMETA(DisplayName = "状态6"),
	State7 UMETA(DisplayName = "状态7"),
	State8 UMETA(DisplayName = "状态8"),
	State9 UMETA(DisplayName = "状态9"),
	State10 UMETA(DisplayName = "状态10"),
	State11 UMETA(DisplayName = "状态11"),
	State12 UMETA(DisplayName = "状态12"),
	State13 UMETA(DisplayName = "状态13"),
	State14 UMETA(DisplayName = "状态14"),
	State15 UMETA(DisplayName = "状态15"),
	State16 UMETA(DisplayName = "状态16")
};

// 只需要把能赋值的属性赋值即可，可以理解为占位符，有些Message需要用某些属性，策划程序沟通好即可
USTRUCT(BlueprintType)
struct FTaskMessageStruct
{
	GENERATED_BODY()

	// TaskActorGUID
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="TaskActorGuid")
	FGuid TaskActorId;

	// 自定义参数，可以和程序沟通具体参数位是什么含义，让程序发出
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="自定义参数")
	TArray<int32> IntParams;

	// 任务目标索引
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="任务目标索引")
	int32 TaskTargetIndex;

	// 物件ID
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="物件ID")
	int32 ItemActorId;

	// 状态
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName="状态")
	ETaskItemState NewState;
};

USTRUCT(BlueprintType)
struct FTaskItemChangeStateMsgStruct
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TaskItemActorId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ETaskItemState NewState;
};

// 任务节点数据
USTRUCT(BlueprintType)
struct FTaskServerDataItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	FTaskServerDataItem()
		: Int32Array()
		  , Guid(FGuid())
		  , IntParam0(0)
		  , IntParam1(0)
		  , IntParam2(0)
		  , IntParam3(0)
		  , bBoolParam0(false)
		  , bBoolParam1(false)
		  , bBoolParam2(false)
		  , bBoolParam3(false)
		  , bBoolParam4(false)
		  , bBoolParam5(false)
		  , bBoolParam6(false)
		  , bBoolParam7(false)
		  , BitParam0(0)
		  , BitParam1(0)
		  , BitParam2(0)
		  , BitParam3(0)
		  , BitParam4(0)
		  , BitParam5(0)
		  , BitParam6(0)
		  , BitParam7(0)
	{
	}

	// 任务：任务Actor坐标X， 任务目标：
	UPROPERTY(BlueprintReadWrite)
	double DoubleParam0;
	// 任务：任务Actor坐标Y， 任务目标：
	UPROPERTY(BlueprintReadWrite)
	double DoubleParam1;
	// 任务：任务Actor坐标Z， 任务目标：
	UPROPERTY(BlueprintReadWrite)
	double DoubleParam2;
	UPROPERTY(BlueprintReadWrite)
	double DoubleParam3;

	// 任务：任务目标Item的RepKey， 任务目标：任务目标状态参数(0:当前进度	1:总进度		78697978-last:任务目标UI选择Format后的本地化Key，以78697978元素为分隔符，代表NEON的ASCII码)
	UPROPERTY(BlueprintReadWrite)
	TArray<int32> Int32Array;

	// 任务：任务ActorGuid， 任务目标：Owner任务ActorGuid
	UPROPERTY(BlueprintReadWrite)
	FGuid Guid;

	// 任务：任务ID，	任务目标：任务目标描述StringTable——Key
	UPROPERTY(BlueprintReadWrite)
	int32 IntParam0;
	UPROPERTY(BlueprintReadWrite)
	int32 IntParam1;
	UPROPERTY(BlueprintReadWrite)
	int32 IntParam2;
	UPROPERTY(BlueprintReadWrite)
	int32 IntParam3;

	// 任务：	， 任务目标：是否显示目标UI
	UPROPERTY(BlueprintReadWrite)
	uint32 bBoolParam0 : 1;
	// 任务：	， 任务目标：如果任务目标UI类型是进度条，是否显示倒计时
	UPROPERTY(BlueprintReadWrite)
	uint32 bBoolParam1 : 1;
	UPROPERTY(BlueprintReadWrite)
	uint32 bBoolParam2 : 1;
	UPROPERTY(BlueprintReadWrite)
	uint32 bBoolParam3 : 1;
	UPROPERTY(BlueprintReadWrite)
	uint32 bBoolParam4 : 1;
	UPROPERTY(BlueprintReadWrite)
	uint32 bBoolParam5 : 1;
	UPROPERTY(BlueprintReadWrite)
	uint32 bBoolParam6 : 1;
	UPROPERTY(BlueprintReadWrite)
	uint32 bBoolParam7 : 1;

	// 0 是任务目标， 1 是任务
	UPROPERTY(BlueprintReadWrite)
	uint8 BitParam0;
	// 任务：任务状态， 任务目标：任务目标状态
	UPROPERTY(BlueprintReadWrite)
	uint8 BitParam1;
	// 任务：任务类型， 任务目标：任务目标UI类型
	UPROPERTY(BlueprintReadWrite)
	uint8 BitParam2;
	UPROPERTY(BlueprintReadWrite)
	uint8 BitParam3;
	UPROPERTY(BlueprintReadWrite)
	uint8 BitParam4;
	UPROPERTY(BlueprintReadWrite)
	uint8 BitParam5;
	UPROPERTY(BlueprintReadWrite)
	uint8 BitParam6;
	UPROPERTY(BlueprintReadWrite)
	uint8 BitParam7;
};

USTRUCT(BlueprintType)
struct FTaskServerDataArray : public FFastArraySerializer
{
	GENERATED_BODY()

	DECLARE_DELEGATE_TwoParams(FOnTaskServerDataRemove, const TArray<int32>&, int32)
	DECLARE_DELEGATE_TwoParams(FOnTaskServerDataAdd, const TArray<int32>&, int32)
	DECLARE_DELEGATE_TwoParams(FOnTaskServerDataChange, const TArray<int32>&, int32)
	DECLARE_DELEGATE(FOnTaskServerDataReceive)

	FTaskServerDataArray() = default;

	void MarkTaskDataDirty(const int32& Index)
	{
		MarkItemDirty(Entries[Index]);
	}

	void MarkTaskArrayDirty()
	{
		MarkArrayDirty();
	}

	// Custom logic for when this item is added/removed/changed on the client
	void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize)
	{
		OnTaskServerDataRemoveDelegate.ExecuteIfBound(TArray<int32>(RemovedIndices), FinalSize);
	}

	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
	{
		OnTaskServerDataAddDelegate.ExecuteIfBound(TArray<int32>(AddedIndices), FinalSize);
	}

	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize)
	{
		OnTaskServerDataChangeDelegate.ExecuteIfBound(TArray<int32>(ChangedIndices), FinalSize);
	}

	void PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters)
	{
		OnTaskServerDataReceiveDelegate.ExecuteIfBound();
	}

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParams)
	{
		return FastArrayDeltaSerialize<FTaskServerDataItem, FTaskServerDataArray>(Entries, DeltaParams, *this);
	}

public:
	FOnTaskServerDataRemove OnTaskServerDataRemoveDelegate;
	FOnTaskServerDataAdd OnTaskServerDataAddDelegate;
	FOnTaskServerDataChange OnTaskServerDataChangeDelegate;
	FOnTaskServerDataReceive OnTaskServerDataReceiveDelegate;

	UPROPERTY(BlueprintReadWrite)
	TArray<FTaskServerDataItem> Entries;
};

template <>
struct TStructOpsTypeTraits<FTaskServerDataArray> : public TStructOpsTypeTraitsBase2<FTaskServerDataArray>
{
	enum
	{
		WithNetDeltaSerializer = true,
	};
};

USTRUCT(BlueprintType)
struct FFastTaskServerData
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite)
	FTaskServerDataArray ServerData;
};

USTRUCT(BlueprintType)
struct FTaskMsgTimeData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "剩余时间显示（秒）")
	int32 LeftTime;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "提示持续时间（秒）")
	int32 ShowTime = 5;
};

UENUM(BlueprintType)
enum class ETaskFinishBannerTypeEnum_ST : uint8
{
	Tips1 UMETA(DisplayName = "Tips1"),
	Tips2 UMETA(DisplayName = "Tips2"),
	Tips3 UMETA(DisplayName = "Tips3")
};

USTRUCT(BlueprintType)
struct FTaskLevelDesc_ST : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "关卡任务配置ID")
	int32 ID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "关卡总时间")
	int32 TotalTime = 1800;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "关卡剩余时间提示")
	TArray<FTaskMsgTimeData> MsgTimeList;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "关卡主线完成Banner")
	ETaskFinishBannerTypeEnum_ST MainLineFinishBanner = ETaskFinishBannerTypeEnum_ST::Tips2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "关卡支线完成Banner")
	ETaskFinishBannerTypeEnum_ST BranchFinishBanner = ETaskFinishBannerTypeEnum_ST::Tips3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "关卡主线完成音效")
	TSoftObjectPtr<UAkAudioEvent> MainLineFinishSound = TSoftObjectPtr<UAkAudioEvent>(
		FSoftObjectPath(TEXT(
			"/Game/WwiseAudio/Events/Default_Work_Unit/Music/Battle/StateCon/bgm_state_complete.bgm_state_complete")));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "关卡支线完成音效")
	TSoftObjectPtr<UAkAudioEvent> BranchFinishSound = TSoftObjectPtr<UAkAudioEvent>(
		FSoftObjectPath(TEXT("/Game/WwiseAudio/Events/Default_Work_Unit/UI/ui_side_finish.ui_side_finish")));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "全部任务完成Banner")
	ETaskFinishBannerTypeEnum_ST AllTaskFinishBanner = ETaskFinishBannerTypeEnum_ST::Tips1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "全部任务完成音效")
	TSoftObjectPtr<UAkAudioEvent> AllTaskFinishSound = TSoftObjectPtr<UAkAudioEvent>(
		FSoftObjectPath(TEXT(
			"/Game/WwiseAudio/Events/Default_Work_Unit/Music/Battle/StateCon/bgm_state_complete.bgm_state_complete")));
};

USTRUCT(BlueprintType)
struct FTaskLineDesc_ST : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "关卡任务链ID")
	int32 ID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "描述")
	FText Desc;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "关卡主线任务依赖链（使用英文逗号分隔）")
	TArray<FString> DependenceLine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "关卡结束任务")
	TArray<int32> EndTask;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override
	{
		EDataValidationResult Result = EDataValidationResult::Valid;

		// ========= 检查是否有基本的配置错误（包括多配了EndTask） =========

		for (int32 Index = 0; Index < DependenceLine.Num(); ++Index)
		{
			const FString& Line = DependenceLine[Index];

			// 空字符串可视为合法，如需非法可改为 Line.IsEmpty()
			if (Line.IsEmpty())
			{
				continue;
			}

			// 检查非法字符（只能是数字或逗号）
			for (TCHAR C : Line)
			{
				const bool bValidChar = (C >= '0' && C <= '9') || (C == ',');
				if (!bValidChar)
				{
					Context.AddError(
						FText::FromString(
							FString::Printf(TEXT("DependenceLine[%d] 含非法字符 '%c'：%s"), Index, C, *Line)
						)
					);
					Result = EDataValidationResult::Invalid;
				}
			}

			// 连续逗号
			if (Line.Contains(TEXT(",,")))
			{
				Context.AddError(
					FText::FromString(
						FString::Printf(TEXT("DependenceLine[%d] 存在连续逗号：%s"), Index, *Line)
					)
				);
				Result = EDataValidationResult::Invalid;
			}

			// 不能以逗号开头或结尾
			if (Line.StartsWith(TEXT(",")) || Line.EndsWith(TEXT(",")))
			{
				Context.AddError(
					FText::FromString(
						FString::Printf(TEXT("DependenceLine[%d] 不能以逗号开头或结尾：%s"), Index, *Line)
					)
				);
				Result = EDataValidationResult::Invalid;
			}

			// 解析成数字并检查不能等于 EndTask
			TArray<FString> Parts;
			Line.ParseIntoArray(Parts, TEXT(","), true);

			for (const FString& Part : Parts)
			{
				int32 Value = FCString::Atoi(*Part);

				if (EndTask.Contains(Value))
				{
					Context.AddError(FText::FromString(
						FString::Printf(TEXT("DependenceLine[%d] 中的任务ID不能包含 EndTask (%d)：%s"), Index, Value, *Line)));
					Result = EDataValidationResult::Invalid;
				}
			}
		}

		if (EndTask.IsEmpty())
		{
			Context.AddError(FText::FromString(TEXT("请至少包含一个结束任务，防止出现卡关")));
			Result = EDataValidationResult::Invalid;
		}

		// ========= 检查是否有逻辑错误（DAG 有向无环图检查） =========

		// 1. 解析全部 DependenceLine 成图
		TMap<int32, TArray<int32>> Graph; // key: 节点ID, value: 后继节点列表

		for (int32 Index = 0; Index < DependenceLine.Num(); ++Index)
		{
			const FString& Line = DependenceLine[Index];
			if (Line.IsEmpty())
			{
				continue;
			}

			TArray<FString> Parts;
			Line.ParseIntoArray(Parts, TEXT(","), true);

			TArray<int32> Values;
			for (const FString& Part : Parts)
			{
				int32 Value = FCString::Atoi(*Part);
				Values.Add(Value);
			}

			// 每个 DependenceLine 表示一条链 A,B,C 则为 A->B, B->C 
			for (int32 i = 0; i + 1 < Values.Num(); ++i)
			{
				Graph.FindOrAdd(Values[i]).Add(Values[i + 1]);
			}
		}

		// 2. DFS 检查环
		TSet<int32> Visiting; // 正在DFS的点，如果DFS某个点两次说明有环 
		TSet<int32> Visited; // 已经查过的起点

		TFunction<bool(int32)> DetectCycle = [&](int32 Node) -> bool
		{
			if (Visited.Contains(Node))
			{
				return false;
			}
			if (Visiting.Contains(Node)) // 找到环
			{
				return true;
			}

			Visiting.Add(Node);

			const TArray<int32>* Nexts = Graph.Find(Node);
			if (Nexts)
			{
				for (int32 Next : *Nexts)
				{
					if (DetectCycle(Next))
					{
						return true;
					}
				}
			}

			Visiting.Remove(Node);
			Visited.Add(Node);
			return false;
		};

		for (const TPair<int32, TArray<int32>>& Pair : Graph)
		{
			if (DetectCycle(Pair.Key))
			{
				Context.AddError(FText::FromString(TEXT("DependenceLine 存在循环依赖，有向图不是 DAG")));
				Result = EDataValidationResult::Invalid;
				break;
			}
		}

		return Result;
	}
#endif
};

//UENUM(BlueprintType)
//enum class ELevelInstanceGrade : uint8
//{
//	Grade1		= 0			UMETA(DisplayName="一级任务"),
//	Grade2		= 1			UMETA(DisplayName="二级任务"),
//	Grade3		= 2			UMETA(DisplayName="三级任务"),
//	Grade4		= 3			UMETA(DisplayName="撤离车站"),
//	Grade5		= 4			UMETA(DisplayName="迷你POI"),
//	Grade6		= 5			UMETA(DisplayName="雷达灯塔"),
//	Grade7		= 6			UMETA(DisplayName="无实体刷怪POI"),
//	Grade8		= 7			UMETA(DisplayName="纯景观POI"),
//	Grade9		= 8			UMETA(DisplayName = "玩法POI"),
//	Grade10		= 9			UMETA(DisplayName = "撤离尾巴阀"),
//};
//

UENUM(BlueprintType)
enum class ELevelInstanceHierachy : uint8
{
	XXLlevel	= 0			UMETA(DisplayName="XXL超大POI"),
	XLlevel		= 1			UMETA(DisplayName="XL超大POI"),
	Llevel		= 2			UMETA(DisplayName="L大POI"),
	Mlevel		= 3			UMETA(DisplayName="M中POI"),
	Slevel		= 4			UMETA(DisplayName="S小POI"),
	XSlevel		= 5			UMETA(DisplayName="XS微型POI"),
};

//UENUM(BlueprintType)
//enum class ELevelInstanceTheme : uint8
//{
//	Theme1		= 0			UMETA(DisplayName="石油湖"),
//	Theme2		= 1			UMETA(DisplayName="冰岛"),
//};

//UENUM(BlueprintType)
//enum class ELevelInstanceVibrant : uint8
//{
//	Theme1 = 0			UMETA(DisplayName = "石油湖白色地貌"),
//	Theme2 = 1			UMETA(DisplayName = "石油湖黑色地貌"),
//};

USTRUCT(BlueprintType)
struct FPOIInfo : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "POI_Info_ID")
	int32 ID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(Categories="POI.Gameplay,POI.Function,POI.Landscape"))
	FGameplayTag POITag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "POI名称")
	FText POIName;

	// 任务ID，为0说明不是任务POI
	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "任务ID")
	int32 TaskID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(Categories="POI.Size"), DisplayName = "POI大小Tag")
	FGameplayTag POISizeTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "POI尺寸标签")
	ELevelInstanceHierachy Hierachy = ELevelInstanceHierachy::Llevel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "POI实际半径")
	int32 NetRadius = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(Categories="POI.MapTheme"), DisplayName = "POI主题Tag")
	FGameplayTag POIThemeTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowedClasses = "/Script/Engine.World"), DisplayName = "POI资源路径")
	TSoftObjectPtr<UWorld> POISoftPtr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, DisplayName = "POI局部地形")
	TSoftObjectPtr<UTexture2D> POIHmap;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override
	{
		EDataValidationResult Result = EDataValidationResult::Valid;

		if (!UGameplayTagsManager::Get().FindTagNode(POITag).IsValid())
		{
			Context.AddError(
				FText::Format(
					FText::FromString(TEXT("InValid Tag With ID ({0}) And Tag ({1}).")),
					FText::AsNumber(ID),
					FText::FromString(POITag.ToString())
				)
			);
			return EDataValidationResult::Invalid;
		}

		if (!UGameplayTagsManager::Get().FindTagNode(POIThemeTag).IsValid())
		{
			Context.AddError(
				FText::Format(
					FText::FromString(TEXT("InValid Tag With ID ({0}) And Tag ({1}).")),
					FText::AsNumber(ID),
					FText::FromString(POIThemeTag.ToString())
				)
			);
			return EDataValidationResult::Invalid;
		}

		if (!UGameplayTagsManager::Get().FindTagNode(POISizeTag).IsValid())
		{
			Context.AddError(
				FText::Format(
					FText::FromString(TEXT("InValid Tag With ID ({0}) And Tag ({1}).")),
					FText::AsNumber(ID),
					FText::FromString(POISizeTag.ToString())
				)
			);
			return EDataValidationResult::Invalid;
		}

		// poi 配置校验
		// 
		//int32 MaxAllowedSize = 0;

		//switch (Hierachy)
		//{
		//case ELevelInstanceHierachy::XXLlevel: MaxAllowedSize = 25600; break;
		//case ELevelInstanceHierachy::XLlevel:  MaxAllowedSize = 12800; break;
		//case ELevelInstanceHierachy::Llevel:   MaxAllowedSize = 11000; break;
		//case ELevelInstanceHierachy::Mlevel:   MaxAllowedSize = 8000;  break;
		//case ELevelInstanceHierachy::Slevel:   MaxAllowedSize = 3200;  break;
		//case ELevelInstanceHierachy::XSlevel:  MaxAllowedSize = 1600;  break;
		//default:
		//	Context.AddWarning(FText::FromString(TEXT("Unknown Hierachy type.")));
		//	return EDataValidationResult::Valid;
		//}

		//if (NetRadius > MaxAllowedSize)
		//{
		//	Context.AddError(
		//		FText::Format(
		//			FText::FromString(TEXT("POI Size ({0}) exceeds max allowed size ({1}) for Hierachy {2}.")),
		//			FText::AsNumber(NetRadius),
		//			FText::AsNumber(MaxAllowedSize),
		//			FText::FromString(UEnum::GetValueAsString(Hierachy))
		//		)
		//	);
		//	return EDataValidationResult::Invalid;
		//}

		if (POISoftPtr.IsNull())
		{
			Context.AddWarning(FText::FromString(TEXT("POI asset path is empty.")));
		}

		if (ID < 1000000 || ID > 9999999)
		{
			Context.AddError(
				FText::Format(
					FText::FromString(TEXT("POI ID ({0}) must be a 7-digit number.")),
					FText::AsNumber(ID)
				)
			);
			return EDataValidationResult::Invalid;
		}

		return Result;
	}
#endif

};

USTRUCT(BlueprintType)
struct FTagAndCount
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Comment;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config", meta=(Categories="POI"), DisplayName = "POItag")
	FGameplayTag SpawnPointTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config", meta=(ClampMin=0), DisplayName = "Count")
	int32 Count = 0;

	// 获取标签深度.
	int32 GetTagDepth() const
	{
		if (!SpawnPointTag.IsValid()) return 0;
		FString TagString = SpawnPointTag.ToString();
		TArray<FString> OutArray;
		TagString.ParseIntoArray(OutArray, TEXT("."), true);
		return OutArray.Num();
	}

	// 重载小于运算符，用于 Sort。
	// 我们希望深度大的排在前面（即深度大的“更小”），这样排序后就是从叶子到根
	bool operator<(const FTagAndCount& Other) const
	{
		return GetTagDepth() > Other.GetTagDepth();
	}
};

UCLASS(BlueprintType)
class UPCGMapScatterConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Config",meta = (Categories = "POI"))
	FGameplayTagContainer MonsterThemeTags;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Comment;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config", DisplayName = "Center")
	FVector Center = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	float BoundaryRadius = 60000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Limits")
	float MinDistXXL = 10000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Limits")
	float MinDistXL = 10000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Limits")
	float MinDistL = 10000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Limits")
	float MinDistM = 7000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Limits")
	float MinDistS = 6000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Limits")
	float MinDistXS = 6000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Limits")
	float MinGapLandscape = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="ScatterConfig",
		Meta = (RowType = "/Script/NeonGame.TaskLineDesc_ST"), DisplayName = "TaskLineGroup")
	FDataTableRowArrayHandle TaskLineGroup;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ScatterConfig",
		Meta = (Categories="POI"))
	TArray<FGameplayTag> NonRepeatablePOITags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="ScatterConfig", DisplayName = "GameplayPOITagAndCount")
	TArray<FTagAndCount> GameplayPOITagAndCount;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpecialRules", DisplayName = "主线任务出现半径范围")
	float MainTaskBoundary = 50000.0f;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override
	{
		EDataValidationResult Result = Super::IsDataValid(Context);

		// 1. 基础校验：检查任务链 DataTable 是否有效
		if (TaskLineGroup.DataTable == nullptr)
		{
			Context.AddError(FText::FromString("Task Line Configuration Table is null or invalid."));
			return EDataValidationResult::Invalid;
		}

		// --- 资源加载：加载全局 POI 信息数据库 ---
		const FString POIDataTablePath = TEXT("/NeonBaseGame/PCG/ToolsHoudini/DT_AllPOIInfo");
		UDataTable* DataTable = LoadObject<UDataTable>(nullptr, *POIDataTablePath);
		if (!IsValid(DataTable))
		{
			Context.AddError(FText::Format(
				FText::FromString("POI Database not found at {0}. Check if the asset was moved or deleted."),
				FText::FromString(POIDataTablePath)));
			return EDataValidationResult::Invalid;
		}

		TArray<FPOIInfo*> AllPoints;
		DataTable->GetAllRows<FPOIInfo>("", AllPoints);

		TArray<FTaskLineDesc_ST*> TaskLines;
		TaskLineGroup.GetRows<FTaskLineDesc_ST>("", TaskLines);
		if (TaskLines.IsEmpty())
		{
			Context.AddError(FText::FromString("No rows selected in Task Line Configuration."));
			return EDataValidationResult::Invalid;
		}

		// 建立临时 ID 映射用于快速检查任务是否存在
		TMap<int32, int32> TaskID2POIID;
		for (auto It : AllPoints)
		{
			if (It && It->TaskID > 0)
			{
				TaskID2POIID.Add(It->TaskID, It->ID);
			}
		}

		// --- 任务路径一致性校验：确保任务链中引用的 ID 在 POI 库中存在 ---
		for (auto It : TaskLines)
		{
			if (It)
			{
				// 检查主线依赖路径
				for (auto Line : It->DependenceLine)
				{
					TArray<FString> AllTaskId;
					Line.ParseIntoArray(AllTaskId, TEXT(","), false);
					for (auto TaskId : AllTaskId)
					{
						int32 CurTaskId = FCString::Atoi(*TaskId);
						if (!TaskID2POIID.Contains(CurTaskId))
						{
							Context.AddError(FText::Format(
								FText::FromString("MainTask ID {0} is missing from POI database."),
								FText::AsNumber(CurTaskId)));
							return EDataValidationResult::Invalid;
						}
					}
				}

				// 检查撤离任务
				for (auto EndTask : It->EndTask)
				{
					if (!TaskID2POIID.Contains(EndTask))
					{
						Context.AddError(FText::Format(
							FText::FromString("EndTask ID {0} is missing from POI database."),
							FText::AsNumber(EndTask)));
						return EDataValidationResult::Invalid;
					}
				}
			}
		}

		if (GameplayPOITagAndCount.IsEmpty())
		{
			Context.AddWarning(
				FText::FromString("GameplayPOITagAndCount is empty. Map will only generate MainLine POIs."));
		}

		// 2. 统计地图上的标签资源分布
		TMap<FGameplayTag, int32> MapTagStats;
		for (const auto POI : AllPoints)
		{
			if (POI)
			{
				MapTagStats.FindOrAdd(POI->POITag)++;
			}
		}

		// 3. 配置合法性校验
		TSet<FGameplayTag> DuplicateCheck;
		TMap<FGameplayTag, int32> ConfigCounts;

		for (const FTagAndCount& Entry : GameplayPOITagAndCount)
		{
			// A. 标签有效性校验
			if (!Entry.SpawnPointTag.IsValid())
			{
				Context.AddWarning(FText::FromString("Configuration contains an invalid or empty GameplayTag."));
			}

			// B. 重复标签检测
			if (DuplicateCheck.Contains(Entry.SpawnPointTag))
			{
				Context.AddWarning(FText::Format(
					FText::FromString("Duplicate Tag entry: {0}. Please merge counts for the same tag."),
					FText::FromName(Entry.SpawnPointTag.GetTagName())));
			}
			DuplicateCheck.Add(Entry.SpawnPointTag);
			ConfigCounts.Add(Entry.SpawnPointTag, Entry.Count);

			// C. 零配额警告
			if (Entry.Count <= 0)
			{
				Context.AddWarning(FText::Format(
					FText::FromString("Tag {0} has a count of 0; this entry will have no effect."),
					FText::FromName(Entry.SpawnPointTag.GetTagName())));
			}

			bool bIsRepeatable = false;
			for (auto It : NonRepeatablePOITags)
			{
				if (It.MatchesTag(Entry.SpawnPointTag))
				{
					bIsRepeatable = true;
					break;
				}
			}

			if (bIsRepeatable)
			{
				// D. 物理资源空缺检查 (MatchesTag 支持父子级匹配)
				int32 AvailableOnMap = 0;
				for (auto& MapPair : MapTagStats)
				{
					if (MapPair.Key.MatchesTag(Entry.SpawnPointTag))
					{
						AvailableOnMap += MapPair.Value;
					}
				}

				if (AvailableOnMap < Entry.Count)
				{
					Context.AddWarning(FText::Format(
						FText::FromString(
							"Insufficient resources: Tag {0} requires {1} points, but only {2} matching points were found."),
						FText::FromName(Entry.SpawnPointTag.GetTagName()),
						FText::AsNumber(Entry.Count), FText::AsNumber(AvailableOnMap)));
				}
			}
		}

		// 4. 层级配额审计：防止子标签需求超出父标签上限
		for (const auto& ParentPair : ConfigCounts)
		{
			FGameplayTag ParentTag = ParentPair.Key;
			int32 ParentQuota = ParentPair.Value;
			int32 ChildrenSum = 0;

			for (const auto& ChildPair : ConfigCounts)
			{
				FGameplayTag ChildTag = ChildPair.Key;
				// 检查层级关系
				if (ChildTag != ParentTag && ChildTag.MatchesTag(ParentTag))
				{
					// 审计直接子节点
					if (ChildTag.GetGameplayTagParents().HasTagExact(ParentTag))
					{
						ChildrenSum += ChildPair.Value;
					}
				}
			}

			if (ChildrenSum > ParentQuota)
			{
				Context.AddError(FText::Format(
					FText::FromString(
						"Quota Conflict: Parent Tag {0} (Quota: {1}) is exceeded by child requirements (Total: {2})."),
					FText::FromName(ParentTag.GetTagName()), FText::AsNumber(ParentQuota),
					FText::AsNumber(ChildrenSum)));
				return EDataValidationResult::Invalid;
			}
		}

		return Result;
	}
#endif
};
