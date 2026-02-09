#pragma once

#include "CoreMinimal.h"
#include "Engine/TriggerVolume.h"
#include "GameFramework/Actor.h"
#include "AI/Character/NeonAICharacter.h"
#include "Engine/DataTable.h"
#include "NeonAIBasePOIActor.h"
#include "AI/Spawn/NeonAISpawnDefines.h"
#include "NeonAISpawnPOIActor.generated.h"

class ANeonAISpawnPOIActor;
class ANeonAISpawnPoint;
class ANeonAISpawnArea;
class ANeonAISpawnTroop;
class INeonAISpawnFeedInterface;
class INeonAISpawnableInterface;
class UNeonAIPOIActorComponent;

UENUM(BlueprintType)
enum class EGenerationType : uint8
{
	//在POIActor配置的POIArea中生成
	POIArea = 0				UMETA(DisplayName = "SpawnInArea"),
	//在POIActor配置的SpawnPoint中生成
	SpawnPoint = 1			UMETA(DisplayName = "SpawnInPoint"),
	//生成巡逻队，直接移动向POIActor
	Troop = 2				UMETA(DisplayName = "SpawnInTroop"),
	//初始就分布在关卡
	Initialize = 3			UMETA(DisplayName = "Initialize"),
	//玩家附近刷新
	NearThePlayer = 4		UMETA(DisplayName = "NearThePlayer"),
	//怪物召唤刷新
	RequestSupport = 5		UMETA(DisplayName = "RequestSupport"),
	//管理另一个POI, 还未实现
	ManagePOIActor = 6		UMETA(DisplayName = "ManagePOIActor"),
	//附近的巢点生成
	NestSpawn = 7			UMETA(DisplayName = "NestSpawn"),
};

USTRUCT(BlueprintType)
struct NEONGAME_API FAIActorData
{
	GENERATED_BODY()

	// AI Pawn
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TSubclassOf<APawn> PawnClass;
	// AI Controller
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TSubclassOf<AAIController> ControllClass;
	// AI BehaviorTree
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<UBehaviorTree> BehaviorTree;
	//// AI 生成数量
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = "0", UIMin = "0"))
	//int32 SpawnCount = 1;
};

UENUM(BlueprintType)
enum class ESpawnType : uint8
{
	//直接生成
	DirectSpawn = 0				UMETA(DisplayName = "DirectSpawn"),
	//补充
	Supplement = 1				UMETA(DisplayName = "Supplement"),
	//补满容量
	Complement = 2				UMETA(DisplayName = "Complement"),
};


USTRUCT(BlueprintType)
struct FEnemySpawnData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	FGameplayTag						SpawnDataTag;

	// AI Pawn
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = bIsShowPawnClass, EditConditionHides, DisplayName = "PawnClass (Deprecated)", DeprecatedProperty, DeprecationMessage = "Use NewProperty <SpawnDataTag> instead"))
	TSubclassOf<APawn>					PawnClass;

	//生成的角色
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (EditCondition = bIsShowActorData, EditConditionHides, DisplayName = "Actor Data (Deprecated)", DeprecatedProperty, DeprecationMessage = "Use NewProperty <SpawnDataTag> instead"))
	FAIActorData						ActorData;

	//生成权重
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	float								GeneratingWeight = 1;

	//容量权重
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	int32								CapacityWeight = 1;

	//默认行为
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	FGameplayTag						Behavior;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (EditCondition = bIsShowForceSearchDistance, EditConditionHides))
	float								ForceSearchDistance = -1;

	//生成方式
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	EGenerationType						GenerationType;

	//生成点Actor
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::SpawnPoint", EditConditionHides))
	TSet<TObjectPtr<ANeonAISpawnPoint>> SpawnInPoints;

	//刷怪区域
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::POIArea", EditConditionHides))
	TSet<TObjectPtr<ANeonAISpawnArea>> SpawnInAreaes;

	//刷怪队列
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::Troop", EditConditionHides))
	TSet<TObjectPtr<ANeonAISpawnTroop>> SpawnInTroops;

	//+++++这些数据编辑器模式下动态计算，不要访问也不要改，逻辑修改可能会出问题

	UPROPERTY(Transient)
	TArray<TObjectPtr<ANeonAISpawnPoint>> CurrentSpawnPoints;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ANeonAISpawnArea>> CurrentSpawnAreaes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ANeonAISpawnTroop>> CurrentSpawnTroops;

	UPROPERTY(Transient)
	uint8 bIsShowPawnClass : 1 = true;

	UPROPERTY(Transient)
	uint8 bIsShowActorData : 1 = true;

	UPROPERTY(Transient)
	uint8 bIsShowForceSearchDistance : 1 = true;

	UPROPERTY(Transient)
	int32 NestSpawnCountNow;

	//-----这些数据编辑器模式下动态计算，不要访问也不要改，逻辑修改可能会出问题
};


USTRUCT(BlueprintType)
struct FNeonAISpawnEntry : public FTableRowBase
{
	GENERATED_BODY()

	// +++++ 配置变量
public:
	//是否启用
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool						bIsEnable = true;

	//延迟执行时
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Meta = (ClampMin = 0, UIMin = 0))
	float						DelayTimeMin = 0;

	//延迟执行时
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Meta = (ClampMin = 0, UIMin = 0))
	float						DelayTimeMax = 0;

	DEFINE_MIN_MAX_CHECKER(DelayTimeMin, DelayTimeMax)

	//叠加计算上一个延迟间隔
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	uint8						bIsDelayTimeWithPrev : 1 = true;

	//怪物容量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType != EGenerationType::ManagePOIActor", EditConditionHides))
	int32						Capacity = 50;

	//容量检测频率
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (DisplayName = "Inspection Frequency Min"))
	float						InspectionFrequency = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	float						InspectionFrequencyMax = 1;

	DEFINE_MIN_MAX_CHECKER(InspectionFrequency, InspectionFrequencyMax)

	//一次生成的容量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Meta = (DisplayName = "One-time Spawn Capacity", ClampMin = 1, UIMin = 1, EditCondition = "GenerationType != EGenerationType::ManagePOIActor", EditConditionHides))
	int32						CapacityOnceSpawn = 1;

	//每生成一只怪的前后间隔，总时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Meta = (/*DisplayName = "Generation Interval"*/EditCondition = "GenerationType != EGenerationType::ManagePOIActor", EditConditionHides))
	float						GenerationInterval = 1;

	//每生成一只怪的前后间隔
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType != EGenerationType::ManagePOIActor", EditConditionHides))
	uint8						bNotRandomGenerationInterval : 1 = false;

	//生效时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	float						LifeTime = 1;

	//距离玩家的最近刷新距离
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::NearThePlayer", EditConditionHides))
	float						InPOIActorRange = TNumericLimits<float>().Max();
	
	//距离玩家的最近刷新距离
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::NearThePlayer", EditConditionHides))
	float						MinDistanceToPlayer;

	//距离玩家的最远刷新距离
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::NearThePlayer", EditConditionHides))
	float						MaxDistanceToPlayer;

	DEFINE_MIN_MAX_CHECKER(MinDistanceToPlayer, MaxDistanceToPlayer)

	//行进速度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::Troop", EditConditionHides))
	float						RateOfMarch;

	//队伍的宽度米
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::Troop", EditConditionHides))
	float						GenerationWidth;

	////队伍的宽度米间隔
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::Troop", EditConditionHides))
	//uint8						bUseTroopWidth : 1 = false;

	//到POI点的距离
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::Troop", EditConditionHides))
	float						DistanceToPOI;

	//队伍宽度的随机波动 米
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::Troop", EditConditionHides))
	float						RandomDeviation;

	//期望召唤次数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::RequestSupport", EditConditionHides))
	int32						DesireRequestTimes;

	//召唤机会
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::RequestSupport", EditConditionHides))
	float						Chance;

	//召唤怪的生成半径
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::RequestSupport", EditConditionHides))
	float						SpawnRange = 2000;

	//召唤怪离玩家有效距离
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::RequestSupport", EditConditionHides))
	float						FarFormPlayerRangeMin = 0;

	//召唤怪离玩家有效距离
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::RequestSupport", EditConditionHides))
	float						FarFormPlayerRangeMax = 3000;// TNumericLimits<float>().Max();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::RequestSupport", EditConditionHides))
	FGameplayTag				RequestSupportSpawnTag;

	DEFINE_MIN_MAX_CHECKER(FarFormPlayerRangeMin, FarFormPlayerRangeMax)

	//支持召唤怪类型
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::RequestSupport", EditConditionHides))
	TSubclassOf<APawn>			RequestSupportPawnClass;		    
																    
	//选择玩家最近点数量											   
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = 1, UIMin = 1, EditCondition = "GenerationType == EGenerationType::NestSpawn", EditConditionHides))
	uint8						NestSpawnCountMin = 1;			    
																    
	//选择玩家最近点数量											   
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = 1, UIMin = 1, EditCondition = "GenerationType == EGenerationType::NestSpawn", EditConditionHides))
	uint8						NestSpawnCountMax = 1;

	DEFINE_MIN_MAX_CHECKER(NestSpawnCountMin, NestSpawnCountMax)

	//生成方式
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	EGenerationType				GenerationType;

	//要生成怪物的数据
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType != EGenerationType::ManagePOIActor", EditConditionHides))
	TArray<FEnemySpawnData>		EnemySpawnDatas;

	//生成点Actor
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditFixedSize, EditCondition = "GenerationType == EGenerationType::SpawnPoint || GenerationType == EGenerationType::NestSpawn", EditConditionHides))
	TSet<TObjectPtr<ANeonAISpawnPoint>> SpawnInPoints;

	//刷怪区域
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditFixedSize, EditCondition = "GenerationType == EGenerationType::POIArea", EditConditionHides))
	TSet<TObjectPtr<ANeonAISpawnArea>> SpawnInAreaes;

	//刷怪队列
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditFixedSize, EditCondition = "GenerationType == EGenerationType::Troop", EditConditionHides))
	TSet<TObjectPtr<ANeonAISpawnTroop>> SpawnInTroops;

	//刷怪POIActor
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditFixedSize, EditCondition = "GenerationType == EGenerationType::ManagePOIActor", EditConditionHides))
	TSet<TObjectPtr<ANeonAISpawnPOIActor>> OtherPOIActors;

	////生成点Actor
	//UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditFixedSize, EditCondition = "GenerationType == EGenerationType::SpawnPoint || GenerationType == EGenerationType::NestSpawn", EditConditionHides, DisplayName = "SpawnPoints(Deprecated)", DeprecatedProperty, DeprecationMessage = "Use NewProperty instead"))
	//TArray<TObjectPtr<ANeonAISpawnPoint>> SpawnPoints;

	////刷怪区域
	//UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditFixedSize, EditCondition = "GenerationType == EGenerationType::POIArea", EditConditionHides, DisplayName = "SpawnAreaes(Deprecated)", DeprecatedProperty, DeprecationMessage = "Use NewProperty instead"))
	//TArray<TObjectPtr<ANeonAISpawnArea>> SpawnAreaes;

	////刷怪队列
	//UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditFixedSize, EditCondition = "GenerationType == EGenerationType::Troop", EditConditionHides, DisplayName = "SpawnTroops(Deprecated)", DeprecatedProperty, DeprecationMessage = "Use NewProperty instead"))
	//TArray<TObjectPtr<ANeonAISpawnTroop>> SpawnTroops;

	//刷怪区域
	//UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = IsSpawnInitialize, EditConditionHides))
	//TArray<TObjectPtr<ANeonAICharacter>> DefaultAICharacters;

	// ----- 配置变量
};

USTRUCT(BlueprintType)
struct FNeonAISpawnWave : public FTableRowBase
{
	GENERATED_BODY()

	// +++++ 配置变量
public:
	//是否启用
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	bool						bIsEnable = true;

	//怪物容量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	int32						WaveCapacity;

	//要生成怪物的数据
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (DeprecatedProperty, DeprecationMessage = "Use NewProperty instead"))
	TArray<FEnemySpawnData>		EnemySpawnDatas;
	// ----- 配置变量
};

//template<>
//struct TStructOpsTypeTraits<FNeonAISpawnEntry> : public TStructOpsTypeTraitsBase2<FNeonAISpawnEntry>
//{
//	enum { WithIdenticalViaEquality = true }; // 启用 == 操作符
//};

UCLASS(BlueprintType, Transient)
class NEONGAME_API UNeonAISpawnEntryState : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FName						SpawnEntryName;

	UPROPERTY()
	FNeonAISpawnEntry			SpawnEntry;

	// +++++ 非配置变量
	float						DelayTimeNow = 0;
	float						LifeTimeNow = 0;
	int32						CapacityNow = 0;
	int32						CapacityOnceSpawnNow = 0;
	float						InspectionFrequencyNow = 0;
	float						GenerationInterval = 0;
	float						GenerationIntervalNow = 0;
	float						AllGeneratingWeight = 0;
	//bool						bCanRequestSupportFinish = false;

	//UPROPERTY()
	//TObjectPtr<UNeonAISpawnEntryState> RequestSupportEntryState = nullptr;

	UPROPERTY()
	TObjectPtr<ANeonAICharacter> RequestSupportPawn = nullptr;

	UPROPERTY()
	TObjectPtr<UNeonAISpawnEntryState> PrevState = nullptr;

	UPROPERTY()
	TObjectPtr<UNeonAISpawnEntryState> NextState = nullptr;

	UPROPERTY()
	TObjectPtr<ANeonAICharacter>GenerationWidthLastPawn = nullptr;

	UPROPERTY()
	EGenerationType				GenerationType;

	//+++ 缓存的对象,为了提高for的效率

	UPROPERTY()
	TArray<TObjectPtr<ANeonAISpawnPoint>> CurrentSpawnPoints;

	UPROPERTY()
	TArray<TObjectPtr<ANeonAISpawnArea>> CurrentSpawnAreaes;

	UPROPERTY()
	TArray<TObjectPtr<ANeonAISpawnTroop>> CurrentSpawnTroops;

	//--- 缓存的对象,为了提高for的效率
	
	//记录当前怪物的权重
	UPROPERTY()
	TMap<TObjectPtr<APawn>, int32>		SpawnedAICharacters;
	// ----- 非配置变量

private:
	UPROPERTY()
	TArray<TObjectPtr<ANeonAISpawnPoint>> SelectSpawnNestPoints;

private:
	template<typename T>
	void CommonSpawnFeedDoUpdateFeedingCapacity(TArray<TObjectPtr<T>> SpawnInPoints);

	void NestSpawnStateReset();
public:
	void NestSpawnStateCheck();

	void ResetCurrentState();
	bool DealTrackableTick(float DeltaTime);
	bool DealTrackableDelayTimeTick(float DeltaTime);
	bool DealTrackableLifeTimeTick(float DeltaTime);
	bool DealTrackableSpawningTick(float DeltaTime);
	bool DealTrackableInspectionFrequencyTick(float DeltaTime);
	bool DealTrackableGenerationIntervalTick(float DeltaTime);
	bool DealTrackableGenerationWidthTick(float DeltaTime);

	bool TestUpdateSpawnCapacity(const FEnemySpawnData& SpawnData, bool bUpdateValue);
	bool UpdateSpawnCapacityOnceSpawn(const FEnemySpawnData& SpawnData);

	void SpawnFeedDoAllUpdateFeedingCapacity();

	UFUNCTION()
	virtual void OnSpawnedAIDead(ACharacter* Character);

	UFUNCTION()
	virtual void OnAICharacterDestroy(AActor* DestroyedActor);

private:
//	bool ShouldShowMyVariable1() const
//	{
//		return MyEnumValue == EMyEnum::Option1 && bEnableVariable;
//	}
};

/* +++++ #65558 【AI底层】刷怪 - 优化版点刷怪*/
USTRUCT(BlueprintType)
struct FNeonAISpawnEntryNameGroup
{
	GENERATED_BODY()

	//当前组运行时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn"/*, meta = (EditCondition = IsIsActiveSpawn, EditConditionHides)*/)
	float		SpawnEntryCurrentTimeMin = 0;
	
	//当前组运行时间
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn"/*, meta = (EditCondition = IsIsActiveSpawn, EditConditionHides)*/)
	float		SpawnEntryCurrentTimeMax = 0;
	
	//重启是否重置Entry状态机, 可能会有问题, 先隐藏
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (EditCondition = false, EditConditionHides))
	uint8		bIsResetStateEveryone : 1 = false;

	//抽取多少个Entry运行
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn"/*, meta = (EditCondition = IsIsActiveSpawn, EditConditionHides)*/)
	uint8		SpawnEntryCurrentCountMin = 0;

	//抽取多少个Entry运行
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn"/*, meta = (EditCondition = IsIsActiveSpawn, EditConditionHides)*/)
	uint8		SpawnEntryCurrentCountMax = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TArray<FName>	EntryNames;

	DEFINE_MIN_MAX_CHECKER(SpawnEntryCurrentTimeMin, SpawnEntryCurrentTimeMax)
	DEFINE_MIN_MAX_CHECKER(SpawnEntryCurrentCountMin, SpawnEntryCurrentCountMax)
};


/* ----- #65558 【AI底层】刷怪 - 优化版点刷怪*/
/*
UCLASS(BlueprintType, DefaultToInstanced, EditInlineNew)
class UNeonAISpawnEntryObject : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ASpawn")
	int32 ActorId = 0;

	//UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Instanced, Category = "Spawn")
	//TObjectPtr<UObject> TestObject = CreateDefaultSubobject<UObject>(TEXT("TestObject"));
};
*/
UCLASS(BlueprintType, ClassGroup = AI, config = NeonAI)
class NEONGAME_API ANeonAISpawnPOIActor : public ANeonAIBasePOIActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ANeonAISpawnPOIActor();

	//UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Instanced, Category = "Spawn")
	//TObjectPtr<UNeonAISpawnEntryObject> EntryObject = CreateDefaultSubobject<UNeonAISpawnEntryObject>(TEXT("EntryObject"));

	//UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	//int32 ActorId = 0;

	// +++++ 配置变量
	
	//是否默认激活刷怪器
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	uint8		bIsActive : 1 = false;

	//是否在暂停状态
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Spawn")
	uint8		bIsPause : 1 = false;

	//POI 的总容量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn"/*, meta = (EditCondition = IsIsActiveSpawn, EditConditionHides)*/)
	int32		POICapacity = 300;

	//容量计算范围
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn"/*, meta = (EditCondition = IsIsActiveSpawn, EditConditionHides)*/)
	float		CapacityRange = 30000;


//	//启动的Entry个数，如果最小值和最大值都是0则无穷个
//	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
//	int32		SpawnEntryEnableCountMin = 0;
//
//	//启动的Entry个数，如果最小值和最大值都是0则无穷个
//	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
//	int32		SpawnEntryEnableCountMax = 0;
//
//#if WITH_EDITOR
//	int32		PrevSpawnEntryEnableCountMin, PrevSpawnEntryEnableCountMax;
//#endif //WITH_EDITOR
//

	////激活POI的Trigger   备注：需要协商，可能不需要这么做，额外用盒子激活即可
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	//TObjectPtr<ATriggerVolume>	TriggerActor = nullptr;


	//生成点Actor
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::SpawnPoint", EditConditionHides))
	TSet<TObjectPtr<ANeonAISpawnPoint>> SpawnInPoints;

	//刷怪区域
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::POIArea", EditConditionHides))
	TSet<TObjectPtr<ANeonAISpawnArea>> SpawnInAreaes;

	//刷怪队列
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::Troop", EditConditionHides))
	TSet<TObjectPtr<ANeonAISpawnTroop>> SpawnInTroops;

	////生成点Actor
	//UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::SpawnPoint", EditConditionHides, DisplayName = "SpawnPoints(Deprecated)", DeprecatedProperty, DeprecationMessage = "Use NewProperty instead"))
	//TArray<TObjectPtr<ANeonAISpawnPoint>> SpawnPoints;

	////刷怪区域
	//UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::POIArea", EditConditionHides, DisplayName = "SpawnAreaes(Deprecated)", DeprecatedProperty, DeprecationMessage = "Use NewProperty instead"))
	//TArray<TObjectPtr<ANeonAISpawnArea>> SpawnAreaes;

	////刷怪队列
	//UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Spawn", meta = (EditCondition = "GenerationType == EGenerationType::Troop", EditConditionHides, DisplayName = "SpawnTroops(Deprecated)", DeprecatedProperty, DeprecationMessage = "Use NewProperty instead"))
	//TArray<TObjectPtr<ANeonAISpawnTroop>> SpawnTroops;

	//POI 初始布怪  
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TArray<TObjectPtr<AActor>> POIInitialization;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TArray<FNeonAISpawnEntryNameGroup> SpawnEntrySelectGroups;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Meta = (EditCondition = IsHasSpawnEntrySelectGroups, EditConditionHides))
	ESelectGroupType RunSelectGroupType = ESelectGroupType::Random;

	//实例运行忽略Table的遍历
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	uint8						bIgnoreSpawnEntryTable : 1 = false;

	//刷新条目
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TMap<FName, FNeonAISpawnEntry> SpawnEntryMap;


	////刷新条目
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	//TMap<FName, FNeonAISpawnEntry*> SpawnEntryMapping;

	//刷新条目
	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	//TArray<FNeonAISpawnEntry> SpawnEntryList;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<UDataTable> SpawnEntryTable;
	// ----- 配置变量

	// +++++ 非配置变量


	UPROPERTY(Transient)
	TArray<TObjectPtr<ANeonAISpawnPoint>> CurrentSpawnPoints;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ANeonAISpawnArea>> CurrentSpawnAreaes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ANeonAISpawnTroop>> CurrentSpawnTroops;

private:
	int32		POICapacityNow = 0;
	int32		GroupSpawnEntryCurrentIndex = INDEX_NONE;
	float		GroupSpawnEntryCurrentTimeNow = 0;
	//FNeonAISpawnEntryNameGroup	SpawnEntryNameGroupNow;

	friend bool UNeonAISpawnEntryState::TestUpdateSpawnCapacity(const FEnemySpawnData& SpawnData, bool bUpdateValue);
	friend void UNeonAISpawnEntryState::OnSpawnedAIDead(ACharacter* Character);

	// AISpawn系统
	UPROPERTY(Transient)
	TObjectPtr<class UNeonAISpawnSubsystem> AISpawnSubsystem = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UNeonAISpawnEntryState>> SpawnEntryStateAlls;


	UPROPERTY(Transient)
	TArray<TObjectPtr<UNeonAISpawnEntryState>> SpawnEntryStateSelects;

	UFUNCTION()
	bool IsIsActiveSpawn() const;

	UFUNCTION()
	bool IsHasSpawnEntrySelectGroups() const;

	// ----- 非配置变量

#if WITH_EDITOR

	virtual void CheckAssets(bool IsPostLoad = false);

	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	virtual void PushSelectionToProxies() override;

	virtual void DrawReferenceActorsDebugLine();

#endif //WITH_EDITOR

//
//#if WITH_EDITOR
//public:
//	template<typename TActorType/*, typename = TEnableIf<TIsDerivedFrom<TActorType, AActor>::Value>::Type*/>
//	static void DrawReferenceSpawnableLines(const AActor* ByReferencedActor, const TSet<TActorType>& ReferencedActors, const FColor& LineColor)
//	{
//		if (ByReferencedActor && !ReferencedActors.IsEmpty())
//		{
//			UWorld* World = ByReferencedActor->GetWorld();
//			const FVector& StartLocation = ByReferencedActor->GetActorLocation();
//			for (TActorType ReferencedActor : ReferencedActors)
//			{
//				auto GetReferencedActor = ReferencedActor.Get();
//				if (GetReferencedActor)
//				{
//					const FVector& EndLocation = GetReferencedActor->GetActorLocation();
//
//					DrawDebugLine(
//						World,
//						StartLocation,
//						EndLocation,
//						LineColor,
//						true, // Persistent lines
//						-1,   // Duration
//						0,    // Depth priority
//						5.0f  // Thickness
//					);
//				}
//			}
//		}
//	}
//
//	template<typename TActorType>
//	static void DrawReferenceSpawnPointLines(const AActor* ByReferencedActor, const TSet<TActorType>& ReferencedActors)
//	{
//		DrawReferenceSpawnableLines(ByReferencedActor, ReferencedActors, FColor::Green);
//	}
//
//	template<typename TActorType>
//	static void DrawReferenceSpawnAreaLines(const AActor* ByReferencedActor, const TSet<TActorType>& ReferencedActors)
//	{
//		DrawReferenceSpawnableLines(ByReferencedActor, ReferencedActors, FColor::Blue);
//	}
//
//	template<typename TActorType>
//	static void DrawReferenceSpawnTroopLines(const AActor* ByReferencedActor, const TSet<TActorType>& ReferencedActors)
//	{
//		DrawReferenceSpawnableLines(ByReferencedActor, ReferencedActors, FColor::Cyan);
//	}
//
//
//
//#endif //WITH_EDITOR


//#if WITH_EDITORONLY_DATA

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "EditorSpawn")
	virtual void SelectReferenceActors();

//#endif // WITH_EDITORONLY_DATA

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void PostLoad() override;
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	//UFUNCTION(BlueprintCallable, Category = "Spawn", meta = (WorldContext = "WorldContextObject"))
	virtual bool IsActive_Implementation() const override;

	//UFUNCTION(BlueprintCallable, Category = "Spawn", meta = (WorldContext = "WorldContextObject"))
	virtual void SetActive_Implementation(bool bActive) override;

private:
	virtual void SetActiveInternal(bool bActive);

public:
	//UFUNCTION(BlueprintCallable, Category = "Spawn", meta = (WorldContext = "WorldContextObject"))
	virtual void SetPause_Implementation(bool bPause) override;

public:
	//UFUNCTION()
	//virtual void OnSpawnedAIDead(ACharacter* Character);

private:
	virtual UNeonAISpawnEntryState* InternalCreateEntryState(TArray<TObjectPtr<UNeonAISpawnEntryState>>& AddtionArray, const FName& LocalEntryName, const FNeonAISpawnEntry& LocalEntry);

	virtual bool DealTrackableSpawnEntryGroup(float DeltaTime);

	virtual bool DealTrackableSpawnEntry(float DeltaTime);

	virtual FNeonAISpawnResult DealTrackableSpawnAreaes(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData);

	virtual FNeonAISpawnResult DealTrackableSpawnPoints(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData);

	virtual FNeonAISpawnResult DealTrackableSpawnNearThePlayer(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData);

	virtual FNeonAISpawnResult DealTrackableSpawnTroop(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData);

	virtual void DealTrackableRequestSupport(UNeonAISpawnEntryState* LocalEntryState);
	virtual FNeonAISpawnResult DealTrackableRequestSupport(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData);

	virtual FNeonAISpawnResult DealTrackableSpawnNest(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData);

	FNeonAISpawnResult SpawnAIActor(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData, FTransform Transform, TScriptInterface<INeonAISpawnableInterface> Spawnable = nullptr);

	FTransform GetRandomTransformFromNavLocation(const FNavLocation& NavLocation, FVector RandomLocation = FVector()) const;

public:
	virtual void OnCallDealTrackableRequestSupport(UNeonAIPOIActorComponent* POIActorComponent) override;
};
