// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AIController.h"
#include "HierarchicalHashGrid2D.h"
#include "IndexedHandle.h"
#include "BehaviorTree/BehaviorTree.h"
#include "Character/NeonCharacterDefines.h"
#include "Curves/CurveFloat.h"
#include "GameFramework/Actor.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RootMotion/VMM_Types.h"
#include "Weapons/NeonWeaponDefine.h"
#include "NeonAICommon.generated.h"

class UNeonAIStateManageComponent;
class UCapsuleComponent;
class UAnimMontage;
class UNeonAIBehaviorStateComponent;
class UNeonAIHatredComponent;
class ANeonAIController;
class ULyraAbilitySystemComponent;
class UNeonAIPerceptionComponent;
class UNeonAIInteractionTargetComponent;
class ALyraCharacter;
class AAIController;
class APawn;
class UPackageMap;

// AI的生成类型，当前有据点AI和通缉AI两种
UENUM(Blueprintable)
enum class ENeonAISpawnType : uint8
{
	Default,
	POI     UMETA(DisplayName = "据点AI"),
	Chase   UMETA(DisplayName = "入侵AI"),
	Wild	UMETA(DisplayName = "野外初始AI"),
	Patrol	UMETA(DisplayName = "巡逻AI"),
	Idle    UMETA(DisplayName = "无行为树的AI"),
	Dev     UMETA(DisplayName = "开发用AI"),
};

// AI的敌人类型
UENUM(Blueprintable)
enum class ENeonAIEnemyTargetType : uint8
{
	Default  UMETA(DisplayName = "普通目标"),
	Chase    UMETA(DisplayName = "追击目标"),
};

// AI生成结果
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonAISpawnResult
{
	GENERATED_BODY()

	UPROPERTY(Transient, BlueprintReadWrite, Category = "AI")
	TObjectPtr<AAIController> AIController = nullptr;

	UPROPERTY(Transient, BlueprintReadWrite, Category = "AI")
	TObjectPtr <APawn> Pawn = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "AI")
	bool SpawnSuccess = false;
};

// AI击杀统计结果，后续可以添加更多字段
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonAIKilledResult
{
	GENERATED_BODY()
	FNeonAIKilledResult()
	{
		KilledAICount = 0;
	}
	FNeonAIKilledResult(int32 InKilledAICount)
	{
		KilledAICount = InKilledAICount;
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	int32 KilledAICount = 0;
};

// 针对敌人的感知类型
UENUM(Blueprintable)
enum class ENeonAIEnemyDetectionMode : uint8
{
    None        UMETA(DisplayName = "默认初始化的null值"),
	Detected    UMETA(DisplayName = "检测到"),
	Perceived   UMETA(DisplayName = "感知到"),
	// 与Identified意义相同
	Recognized  UMETA(DisplayName = "识别到"),
};

// 感知通道
UENUM(BlueprintType)
enum class ENeonAISenseType : uint8
{
	Sight		UMETA(DisplayName = "视觉"),
	Hear		UMETA(DisplayName = "听觉"),
	Damage		UMETA(DisplayName = "伤害"),
	Broadcast   UMETA(DisplayName = "传播"),
	Force		UMETA(DisplayName = "强制添加"),
};

// AI仇恨桶类型
UENUM(BlueprintType)
enum ENeonAIHatredBucketType : uint8
{
	P1 = 0,
	P2 = 1,
	P3 = 2,
	Max UMETA(Hidden),
};

// AI聚焦优先级
UENUM(BlueprintType)
enum class ENeonAIFocusPriority : uint8
{
	Default = 0,
	Move = 1,
	Gameplay = 2,
};

UENUM(BlueprintType)
enum class ENeonAIMoveDirection : uint8
{
	Forward = 0,
	Backward = 1,
	Left = 2,
	Right = 3,
	Max,
};

// Larger values indicate higher visibility control priority
UENUM(BlueprintType)
enum class ENeonAIVisibilityPriority : uint8
{
	Default = 0					UMETA(DisplayName = "Default"),
	Anim = 1					UMETA(DisplayName = "Animation"),
	Mass = 2					UMETA(DisplayName = "Mass"),
	Dead = 3					UMETA(DisplayName = "Dead"),
	Pool = 4					UMETA(DisplayName = "Pool"),
	Max							UMETA(Hidden)
};

#pragma region [Utility]

UENUM(BlueprintType)
enum class ENeonAIDistanceCalculateMethod : uint8
{
	Default = 0							UMETA(DisplayName = "默认"),
	IgnoreCapsuleRadius = 1				UMETA(DisplayName = "忽略胶囊体半径"),
	ProjectedToNav = 2					UMETA(DisplayName = "投影到导航面"),
	ProjectedToNavAndIgnoreCapsule = 3  UMETA(DisplayName = "投影到导航面并且忽略胶囊体半径"),
};

#pragma endregion 

#pragma region [Injured]

UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class ENeonAILimbInjuredFlags : uint8
{
	None    = 0         ,
	Limb1    = 1 << 0    UMETA(DisplayName = "Limb 1 (Front Left)"),
	Limb2    = 1 << 1    UMETA(DisplayName = "Limb 2 (Front Right)"),
	Limb3    = 1 << 2    UMETA(DisplayName = "Limb 3 (Mid Left)"),
	Limb4    = 1 << 3    UMETA(DisplayName = "Limb 4 (Mid Right)"),
	Limb5    = 1 << 4    UMETA(DisplayName = "Limb 5 (Rear Left)"),
	Limb6    = 1 << 5    UMETA(DisplayName = "Limb 6 (Rear right)"),
    
	// 预留扩展位
	Limb7    = 1 << 6    UMETA(DisplayName = "Limb 7 预留扩展1"),
	Limb8    = 1 << 7    UMETA(DisplayName = "Limb 8 预留扩展2")
};
ENUM_CLASS_FLAGS(ENeonAILimbInjuredFlags);

UENUM(BlueprintType)
enum class ENeonAILimbInjuredAnimState : uint8
{
	Default = 0,
	Injured3 = 1,
	Injured4 = 2,
	Injured34 = 3,
	Injured56 = 4,
	Dead = 5,
};

#pragma endregion

#pragma region [Hit&Damage]

/**受击类型*/
UENUM()
enum class EHitType : uint8
{
	Default	      UMETA(DisplayName = "默认"),
	Weapon	      UMETA(DisplayName = "武器"),
	Grenade	      UMETA(DisplayName = "榴弹"),
	MonsterMelee  UMETA(DisplayName = "怪物近战"),
};

/* 怪物体型 */
UENUM(BlueprintType)
enum class ENeonMonsterSizeType : uint8
{
	Tiny = 0    UMETA(DisplayName = "微型"),  // 微型  
	Small       UMETA(DisplayName = "小型"),  // 小型  
	Medium      UMETA(DisplayName = "中型"),  // 中型  
	Large       UMETA(DisplayName = "大型"),  // 大型  
	Huge        UMETA(DisplayName = "超大型"), // 超大型
	Max			UMETA(Hidden),
};

// AI攻击&受击相关数据
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonAIDamageData
{
	GENERATED_BODY()

	/**攻击等级.用于判断是否高于护甲等级 The level of this Weapon, regard as HitLevel.*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonAI|HitData")
	int32 AttackLevel = 1;

	/**攻击冲量大小. The normal impulse when attack.*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonAI|HitData")
	float AttackImpulse = 100.0f;

	/**Hit攻击值. 仅作用于受击动画反馈, 并非血量计算相关参数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonAI|HitData")
	float HitVal = 10.0f;

	/**Hit类型. 用来对不同攻击类型做不同处理逻辑 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonAI|HitData")
	EHitType HitType = EHitType::Default;

	/**是否对所有目标都造成伤害 [无视阵营和体型规则] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeonAI|HitData")
	bool bDamageAllTargets = false;
};
#pragma endregion

#pragma region [Modifier]

// UENUM(BlueprintType)
// enum ENeonAIModifierType
// {
// 	Independent = 0,
// };

UCLASS(Abstract, BlueprintType, EditInlineNew, Blueprintable)
class UNeonAIModifierBase : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	float ModifyValue(const float AxisValue, const float OriginalValue);
	virtual float ModifyValue_Implementation(const float AxisValue, const float OriginalValue) const { return 0.f; } 
};

UCLASS(DisplayName="MapToRange")
class UNeonAIModifier_MapToRange : public UNeonAIModifierBase
{
	GENERATED_BODY()

public:
	virtual float ModifyValue_Implementation(const float AxisValue, const float OriginalValue) const override
	{
		const float MapValue = FMath::GetMappedRangeValueClamped(Input, Output, AxisValue);
		return bApplyAsScale ? MapValue * OriginalValue : MapValue;
	}

	UPROPERTY(EditAnywhere)
	FVector2D Input = FVector2D(1.f, 4.f);
	UPROPERTY(EditAnywhere)
	FVector2D Output = FVector2D(1.f, 4.f);

	// 应用为缩放，否则应用为值返回
	UPROPERTY(EditAnywhere)
	uint8 bApplyAsScale : 1 = true;
};

UCLASS(DisplayName="Curve")
class UNeonAIModifier_Curve : public UNeonAIModifierBase
{
	GENERATED_BODY()

public:
	virtual float ModifyValue_Implementation(const float AxisValue, const float OriginalValue) const override
	{
		if (Curve.ExternalCurve)
		{
			return Curve.ExternalCurve->GetFloatValue(AxisValue) * OriginalValue;
		}
		const FRichCurve* RichCurve = Curve.GetRichCurveConst();
		if (RichCurve && RichCurve->GetNumKeys() > 0)
		{
			return RichCurve->Eval(AxisValue, OriginalValue) * OriginalValue;
		}
		return OriginalValue;
	}
	
	UPROPERTY(EditAnywhere, meta=(ShowOnlyInnerProperties))
	FRuntimeFloatCurve Curve;
};

#pragma endregion 

#pragma region [Event]

// AI事件类型
UENUM(meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class ENeonAIAbilityEventType : uint16
{
	None = 0									UMETA(Hidden),
	Injured = 1 << 0							UMETA(DisplayName = "受伤"),
	AttackHit = 1 << 1							UMETA(DisplayName = "攻击命中"),
	AttackStart = 1 << 2						UMETA(DisplayName = "攻击开始"),
	All = Injured | AttackHit | AttackStart		UMETA(Hidden)
};
ENUM_CLASS_FLAGS(ENeonAIAbilityEventType);

// 入侵事件
USTRUCT(BlueprintType)
struct FNeonAIInvasionEventData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FGameplayTag EventTag;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TWeakObjectPtr<const AActor> Instigator;

	// 
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FTransform InstigatorTransform;

	// 触发事件的Actor
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TWeakObjectPtr<const AActor> Trigger;

	// 触发事件位置
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FTransform TriggerTransform;

	// 事件强度
	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta=(ClampMin="0.0", UIMin="0.0", ClampMax="10.0", UIMax="10.0"))
	float Magnitude = 1.f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	double StartTime = -1.f;

	//UPROPERTY(EditAnywhere)
	float ValidPeriod = 1000.f;
};

// 入侵事件运行时数据
USTRUCT(BlueprintType)
struct FNeonAIInvasionEventRuntimeData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TArray<FVector> SpawnCenterPoints;

	UPROPERTY(EditAnywhere)
	TArray<FNeonAISpawnResult> SpawnResults;
};

// 入侵事件类型
UENUM(BlueprintType)
enum class ENeonAIInvasionEventType : uint8
{
	Wild			UMETA(DisplayName = "野外触发"),
	Task			UMETA(DisplayName = "任务触发"),
	Max				UMETA(Hidden),
};

// 虫巢大小
UENUM(BlueprintType)
enum class ENeonAIHiveType : uint8
{
	Small = 0		UMETA(DisplayName = "小型"),
	Medium = 1		UMETA(DisplayName = "中型"),
	Large = 2		UMETA(DisplayName = "大型"),
	Max				UMETA(Hidden),
};

#pragma endregion

#pragma region [Entity]

USTRUCT(BlueprintType)
struct FNeonAIHandle : public FIndexedHandleBase
{
	GENERATED_BODY()

	static const FNeonAIHandle InvalidHandle;

	FNeonAIHandle() = default;
	
	FNeonAIHandle(int32 InIndex, uint32 InSerialNumber) : FIndexedHandleBase(InIndex, InSerialNumber)
	{
	}

	FString ToString() const
	{
		return FString::Printf(TEXT(" FNeonAIHandle[%d, %u] "), Index, SerialNumber);
	}

	bool operator==(const FNeonAIHandle& Other) const
	{
		return FIndexedHandleBase::operator==(Other);
	}

	bool operator!=(const FNeonAIHandle& Other) const
	{
		return !operator==(Other);
	}

	int32 GetIndex() const { return Index; }
	uint32 GetSerialNumber() const { return SerialNumber; }

	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
	{
		int32 LocalIndex = GetIndex();
		uint32 LocalSerialNumber = GetSerialNumber();

		Ar << LocalIndex;
		Ar << LocalSerialNumber;

		if (Ar.IsLoading())
		{
			SetIndex(LocalIndex);
			SetSerialNumber(LocalSerialNumber);
		}

		bOutSuccess = true;
		return true;
	}

	friend class UNeonAISpawnSubsystem;
};

template<>
struct TStructOpsTypeTraits<FNeonAIHandle> : public TStructOpsTypeTraitsBase2<FNeonAIHandle>
{
	enum
	{
		WithNetSerializer = true,
		WithIdenticalViaEquality = true
	};
};

typedef FIndexedHandleManager<FNeonAIHandle> FNeonAIHandleManager;

typedef THierarchicalHashGrid2D<2, 4, FNeonAIHandle> FNeonAIHashGrid2D;

#pragma endregion

#pragma region [Grid]

USTRUCT(BlueprintType)
struct FNeonGridHandle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	int32 Index = INDEX_NONE;
	
	UPROPERTY(EditAnywhere)
	uint32 SerialNumber = 0;

	FNeonGridHandle() = default;

	FNeonGridHandle(int32 InIndex, uint32 InSerialNumber) : Index(InIndex), SerialNumber(InSerialNumber)
	{
	}
	
	FString ToString() const
	{
		return FString::Printf(TEXT("FNeonGridHandle[%d, %u]"), Index, SerialNumber);
	}

	bool IsValid() const { return Index >= 0; }

	void Invalidate() { Index = INDEX_NONE; }

	int32 GetIndex() const { return Index; }
	void SetIndex(int32 InIndex) { Index = InIndex; }
	
	uint32 GetSerialNumber() const { return SerialNumber; }
	void SetSerialNumber(uint32 InSerialNumber) { SerialNumber = InSerialNumber; }

	bool operator==(const FNeonGridHandle& Other) const
	{
		return Index == Other.Index && SerialNumber == Other.SerialNumber;
	}
	bool operator!=(const FNeonGridHandle& Other) const
	{
		return !operator==(Other);
	}

	friend uint32 GetTypeHash(const FNeonGridHandle& Handle)
	{
		return HashCombine(GetTypeHash(Handle.Index), GetTypeHash(Handle.SerialNumber));
	}
};

// 存储在网格中的对象条目
USTRUCT(BlueprintType)
struct FNeonGridObject
{
	GENERATED_BODY()
	
	// 指向实际对象的指针，或一个唯一ID
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TWeakObjectPtr<AActor> Actor;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 UniqueID = 0; // 如果不用Actor指针，可以用唯一ID

	// 对象的二维包围盒，用于计算位置和范围
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FBox2D Bounds = FBox2D(FVector2D(0.f, 0.f), FVector2D(0.f, 0.f));

	// --- 为了快速更新和移除，存储对象当前所在的位置 ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GridLevel = 0;      // 存储在哪一层
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FIntPoint CellCoords = FIntPoint(0, 0); // 存储在哪个单元格
};

// 代表一个单元格，包含该单元格内的对象列表
USTRUCT(BlueprintType)
struct FNeonGridCell
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<int32> ObjectIndices; // 存储对象的索引，而不是对象本身，更高效
};

// 代表一个网格层级
USTRUCT(BlueprintType)
struct FNeonGridLevel
{
	GENERATED_BODY()
	
	// 使用TMap作为稀疏网格，只存储非空的单元格，节省内存
	// FIntPoint是单元格的坐标 (X, Y)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TMap<FIntPoint, FNeonGridCell> Cells;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	// 该层级的单元格大小
	float CellSize = 0;
};

// 主数据结构类
USTRUCT(BlueprintType)
struct FNeonHierarchicalGrid2D
{
	GENERATED_BODY()

	FNeonHierarchicalGrid2D(float BaseCellSize = 500.f, int32 NumLevels = 2, float LevelScaleFactor = 4.f)
	{
		Initialize(BaseCellSize, NumLevels, LevelScaleFactor);
	}
	
	// 初始化网格
	void Initialize(float BaseCellSize, int32 NumLevels, float LevelScaleFactor = 2.0f);

	// 添加、移除、更新对象
	bool AddObject(AActor* Actor, int32 UniqueID);
	bool RemoveObject(int32 UniqueID);
	bool UpdateObject(AActor* Actor, int32 UniqueID);

	// 核心功能：查找指定位置和半径内的所有对象
	void FindNearbyObjects(const FVector2D& Location, float Radius, TArray<AActor*>& OutActors) const;

protected:
	// 所有网格层级的列表
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FNeonGridLevel> Levels;

	// 存储所有对象的中央仓库
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FNeonGridObject> AllObjects;
	
	// 为了通过UniqueID快速找到对象在AllObjects数组中的索引
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<int32, int32> ObjectIndexMap;

	// 辅助函数
	FIntPoint GetCellCoords(const FVector2D& Position, float CellSize) const;
	int32 DetermineGridLevelForObject(const FBox2D& Bounds) const;

private:
	uint8 bInitialized : 1 = false;
};

UCLASS()
class UNeonGridBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static void InitializeGrid(FNeonHierarchicalGrid2D& Grid, float BaseCellSize, int32 NumLevels, float LevelScaleFactor = 2.0f);

	UFUNCTION(BlueprintCallable)
	static bool AddObjectToGrid(FNeonHierarchicalGrid2D& Grid, AActor* Actor, int32 UniqueID);

	UFUNCTION(BlueprintCallable)
	static bool RemoveObjectFromGrid(FNeonHierarchicalGrid2D& Grid, int32 UniqueID);

	UFUNCTION(BlueprintCallable)
	static bool UpdateObjectInGrid(FNeonHierarchicalGrid2D& Grid, AActor* Actor, int32 UniqueID);

	UFUNCTION(BlueprintCallable)
	static void FindNearbyObjectsInGrid(FNeonHierarchicalGrid2D& Grid, const FVector2D& Location, float Radius, TArray<AActor*>& OutActors);
};

#pragma endregion

#pragma region [Anim]

// AI 动画蒙太奇选择类型
UENUM(BlueprintType)
enum class ENeonAIAnimMontageChooserType : uint8
{
	Default = 0			UMETA(DisplayName = "默认"),
	Born				UMETA(DisplayName = "出生"),
	Ability				UMETA(DisplayName = "技能"),
	Hit					UMETA(DisplayName = "受击"),
	Death				UMETA(DisplayName = "死亡"),
	Custom				UMETA(DisplayName = "自定义"),
};

// AI 动画逻辑状态
USTRUCT(BlueprintType)
struct FNeonAIAnimLogicState
{
	GENERATED_BODY()

	FNeonAIAnimLogicState(const FGameplayTag& InStanceTag, const FGameplayTag& InGaitTag)
		: StanceTag(InStanceTag), GaitTag(InGaitTag)
	{}

	FNeonAIAnimLogicState() = default;

	bool IsValid() const
	{
		return (StanceTag.IsValid() && GaitTag.IsValid()) || AnimPattern != NAME_None;
	}

	// Deprecated use AnimPattern instead
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, meta=(Categories="Monster.Stance"))
	FGameplayTag StanceTag;

	// Deprecated use AnimPattern instead
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, meta=(Categories="Monster.Gait"))
	FGameplayTag GaitTag;
	
	// UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(Categories="RotationMode"))
	// FGameplayTag RotationModeTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (GetOptions = "/Script/NeonGame.NeonAIAnimSettings.GetAllStanceGaitCombinations"))
	FName AnimPattern = NAME_None;
};

// AI出生动画配置
USTRUCT(BlueprintType)
struct NEONGAME_API FNeonAIBornMontageConfig
{
	GENERATED_BODY()
	// 配置对应的出生动画
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	TObjectPtr<UAnimMontage> Montage = nullptr;
	// 支持的生成类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	TSet<ENeonAISpawnType> SupportedSpawnType{ENeonAISpawnType::Default};
	// 是否需要在服务器端播放
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	bool bShouldRunOnServer = true;
	// 服务器端播放动画时是否刷新骨骼姿态
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI", meta = (EditCondition = "bShouldRunOnServer", EditConditionHides = true))
	bool bTickPoseAndRefreshBones = false;
};

#pragma endregion

#pragma region [Weapon]

UENUM(BlueprintType)
enum class ENeonAIFireHitArea : uint8
{
	Miss,
	Capsule		UMETA(DisplayName = "胶囊体"),
	Head		UMETA(DisplayName = "头部"),
	Torso		UMETA(DisplayName = "躯干"),
	Arm			UMETA(DisplayName = "手臂"),
	Leg			UMETA(DisplayName = "腿部")
};

USTRUCT(BlueprintType)
struct FNeonAIFireHitBoneGroup
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere)
	ENeonAIFireHitArea Area = ENeonAIFireHitArea::Torso;

	UPROPERTY(EditAnywhere)
	TArray<FName> Bones; // “head”、“spine_03” 等

	UPROPERTY (EditAnywhere)
	FRuntimeFloatCurve WeightVsDist; // 距离修正权重（0..1）
};

USTRUCT (BlueprintType)
struct FNeonAIFireConfig
{
	GENERATED_BODY ()
	// 命中率
	UPROPERTY (EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.0", ClampMax="1.0"))
	float BaseHitChance = 0.35f;

	// 距离修正（乘），横轴单位：厘米；若无键，则返回 1
	UPROPERTY (EditAnywhere, BlueprintReadWrite)
	FRuntimeFloatCurve HitChanceVsDist;

	// 遮挡惩罚系数（0..1）
	UPROPERTY (EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.0", ClampMax="1.0"))
	float OcclusionPenalty = 1.0f;

	// 部位分布与抖动
	UPROPERTY (EditAnywhere, BlueprintReadWrite)
	TArray<FNeonAIFireHitBoneGroup> BoneGroups;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float BoneJitterRadius = 3.0f; // cm

	// 命中时选择 “骨骼命中” vs “胶囊命中” 的概率
	UPROPERTY (EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.0", ClampMax="1.0"))
	float BoneHitBias = 0.8f;

	// 一般散布（均在命中 / 未命中下生效，单位：度）
	UPROPERTY (EditAnywhere, BlueprintReadWrite)
	float SpreadHalfAngleDeg = 0.5f;

	// 未命中角锥（近 / 远）
	UPROPERTY (EditAnywhere, BlueprintReadWrite)
	float MissConeNearDeg = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MissConeFarDeg = 6.0f;

	// 超过该距离（米）使用远距离角
	UPROPERTY (EditAnywhere, BlueprintReadWrite)
	float MissConeFarAtMeters = 50.f;

	// 命中磁吸半径（cm，0 关闭；会被世界阻挡阻断，不会穿墙）
	UPROPERTY (EditAnywhere, BlueprintReadWrite)
	float MagnetRadius = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxRange = 20000.f; // cm

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	// 随机复现
	UPROPERTY (EditAnywhere, BlueprintReadWrite)
	int32 SeedSalt = 1337;

	// 调试绘制
	UPROPERTY (EditAnywhere, BlueprintReadWrite)
	bool bDebug = false;
};

USTRUCT(BlueprintType)
struct FNeonAIFireContext
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AActor> Shooter = nullptr;

	UPROPERTY(BlueprintReadWrite)
	FVector ShootSocketOffset = FVector::Zero();

	
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<USkeletalMeshComponent> WeaponMesh = nullptr;

	UPROPERTY(BlueprintReadWrite)
	FName FireSocket = NAME_None;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AActor> FireTargetActor = nullptr;

	UPROPERTY(BlueprintReadWrite)
	FVector FireTargetLocation = FVector::ZeroVector;	

	UPROPERTY(BlueprintReadWrite)
	float WorldTimeSeconds = 0.f;

	UPROPERTY(BlueprintReadWrite)
	FVector TargetVelocity = FVector::ZeroVector;

	// 连发编号（用于可复现随机）
	UPROPERTY (BlueprintReadWrite)
	int32 ShotIndex = 0;
};

UCLASS ()
class UNeonAIFireBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY ()
	
public:
	UFUNCTION (BlueprintCallable, Category="AI|Combat")
	static bool ComputeBotFireSolution (const UObject* WorldContext, const FNeonAIFireContext& Ctx, const FNeonAIFireConfig& Cfg,
	                                    FVector& OutMuzzleLoc, FVector& OutAimDir, bool& OutWillHit,
	                                    ENeonAIFireHitArea& OutArea, FName& OutBoneName, FVector& OutIntendedPoint, FHitResult& OutActualHitResult);
	
private:
	static float EvalHitChance (float Distance, const FRuntimeFloatCurve& Curve, float Base);
	static FVector RandomInCone (const FVector& Fwd, float HalfAngleDeg, FRandomStream& Rng);
	static bool GetTargetCapsuleOrMesh (AActor* Target, USkeletalMeshComponent*& OutMesh, UCapsuleComponent*& OutCapsule,
	FVector& OutCenter, float& OutHalfH, float& OutRadius);
	static FVector RandomPointOnCapsule (const FVector& Center, const FVector& Up, float HalfH, float Radius, FRandomStream& Rng);
	static FName PickBoneAndArea (const USkeletalMeshComponent* Mesh, const TArray<FNeonAIFireHitBoneGroup>& Groups, float Distance,
	ENeonAIFireHitArea& OutArea, FRandomStream& Rng);

	static ENeonAIFireHitArea GetAreaFromBoneName(const FName& BoneName);

	static TArray<TWeakObjectPtr<const AActor>> GetShootWeaponIgnoreActors(ACharacter* Character);
};
	
#pragma endregion

#pragma region

// 伤害刺激上下文
USTRUCT(BlueprintType)
struct FNeonAIDamageStimulusContext
{
	GENERATED_BODY()

	// 伤害来源
	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<AActor> Instigator = nullptr;

	// 被刺激对象，通常为Controller
	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<AActor> StimulatedActor = nullptr;

	// 被刺激对象的Avatar
	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<AActor> StimulatedAvatar = nullptr;

	// 子弹碰撞触发类型
	UPROPERTY(BlueprintReadWrite)
	EBulletUploadHitType HitType = EBulletUploadHitType::None;

	// 伤害上下文
	UPROPERTY(BlueprintReadWrite)
	FNeonDamageContext DamageContext;

	// 伤害结果
	UPROPERTY(BlueprintReadWrite)
	FNeonDamageResult DamageResult;
};

#pragma endregion 

namespace UE::NeonAI
{
	// TODO: 封装两个统一的接口
	UNeonAIInteractionTargetComponent* GetInteractionTargetComponent(const AActor* Actor);

	UNeonAIPerceptionComponent* GetPerceptionComponent(AActor* Actor);

	UNeonAIHatredComponent* GetHatredComponent(const AActor* Actor);
	
	UNeonAIStateManageComponent* GetStateManageComponent(const AActor* Actor);

	UBrainComponent* GetBrainComponent(const AActor* Actor);

	ANeonAIController* GetNeonAIController(const AActor* Actor);

	ULyraAbilitySystemComponent* GetLyraAbilitySystemComponent(AActor* Actor);

	// 计算两个Actor之间的Z轴偏移量
	float GetZOffsetBetweenTwoActor(const AActor* ActorA, const AActor* ActorB);

	FGameplayTagContainer CombineObservedEventTags(int32 ObservedTypes);

	FGameplayTag GetGameplayTagAtDepth(const FGameplayTag& OriginalTag, int32 DesiredDepth);

	// 计算输入向量到VMM输入方向的映射
	EInputDirection CalculateInputDirection(const FVector& A, const FVector& B,float* const OutAngle = nullptr);
}

// AI的归属分类Tag
namespace UE::NeonAIAffiliationTag
{
	const FName Affiliation_QuestMonsterTag			= TEXT("StatusTag.AI.Affiliation.QuestMonster");
	const FName Affiliation_TrackMonsterTag			= TEXT("StatusTag.AI.Affiliation.TrackMonster");
	const FName Affiliation_TerritoryMonsterTag		= TEXT("StatusTag.AI.Affiliation.TerritoryMonster");
	const FName Affiliation_PatrollingMonsterTag	= TEXT("StatusTag.AI.Affiliation.PatrollingMonster");
	const FName Affiliation_RoamingMonsterTag		= TEXT("StatusTag.AI.Affiliation.RoamingMonster");
	const FName Affiliation_ChaseMonsterTag			= TEXT("StatusTag.AI.Affiliation.ChaseMonster");
}