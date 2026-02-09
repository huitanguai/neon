#pragma once

#include "Engine/TriggerVolume.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"

#include "AI/NeonAICommon.h"
#include "NeonAISpawnVolume.generated.h"

class APawn;
class AAIController;
class UBehaviorTree;
class UBillboardComponent;
class UArrowComponent;

//AI Spawn标记点
UCLASS(Blueprintable, HideCategories = (Rendering, Input, SaveGame, Networking, Replication, Physics, Brush, HLOD))
class AAISpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AAISpawnPoint();

	// 如果生成点上的资源Tag为空，则默认用对应AIVolume的Tag；不为空则使用此Tag生成AI
	UPROPERTY(EditAnywhere, Category = "Spawn")
	FGameplayTag AIAssetTag;
protected:
#if WITH_EDITORONLY_DATA
	/** 编辑器编辑图标 */
	UPROPERTY(VisibleDefaultsOnly, Category = Sprite)
	TObjectPtr<UBillboardComponent> SpriteComponent = nullptr;

	UPROPERTY(VisibleDefaultsOnly)
	TObjectPtr<UArrowComponent> ArrowComponent = nullptr;
#endif
};

USTRUCT(BlueprintType)
struct FAISpawnPointInfo
{
	GENERATED_BODY()

	FAISpawnPointInfo()
	{

	}

	FAISpawnPointInfo(const FVector& InLocation, const FQuat& InRotation, const FGameplayTag& InAIAssetTag)
		:Location(InLocation), Rotation(InRotation), AIAssetTag(InAIAssetTag)
	{

	}

	FAISpawnPointInfo(const FAISpawnPointInfo& AISpawnPointInfo) {
		Location = AISpawnPointInfo.Location;
		Rotation = AISpawnPointInfo.Rotation;
		AIAssetTag = AISpawnPointInfo.AIAssetTag;
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	FVector Location;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	FQuat Rotation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	FGameplayTag AIAssetTag;
};

//AI Spawn标记区域
UCLASS(ClassGroup = AI, config = NeonAI)
class AAISpawnVolume : public ATriggerVolume
{
	GENERATED_UCLASS_BODY()

public:
	UFUNCTION(BlueprintCallable)
	void PauseSpawnTimer(bool bPause);

protected:
	// 是否使用NPCAI Tag配置，如果配置了Tag则不需要单独配置Pawn、Controller和BT, Tag功能还未实现
	UPROPERTY(EditAnywhere, Category = "Spawn")
	bool bUseAIAssetTag = false;
	// NPCAI Asset Tag
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (EditCondition = "bUseAIAssetTag"))
	FGameplayTag AIAssetTag;
	// NPCAI Character
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (EditCondition = "!bUseAIAssetTag"))
	TSubclassOf<APawn> PawnCls;
	// NPCAI Controller
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (EditCondition = "!bUseAIAssetTag"))
	TSubclassOf<AAIController> CtrlCls;
	// NPCAI BehaviorTree
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (EditCondition = "!bUseAIAssetTag"))
	TObjectPtr<UBehaviorTree> BT;
	// NPCAI 生成数量
	UPROPERTY(EditAnywhere, Category = "Spawn")
	uint32 SpawnCnt = 1;
	// 是否自动生成，如果为false则有玩家角色进入volume后再生成
	UPROPERTY(EditAnywhere, Category = "Spawn")
	bool bAutoSpawn = false;
	// 是否搜索附近的导航面，让其生成在导航上
	UPROPERTY(EditAnywhere, Category = "Spawn")
	bool bEnsureNavigable = false;
	// 限制触发Volume的玩家UClass类型，为了后续区分是否支持NPC触发
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (EditCondition = "!bAutoSpawn"))
	TObjectPtr<UClass> TriggerFilterClass = ACharacter::StaticClass();
	// Spawner NPCAI的时间间隔
	UPROPERTY(EditAnywhere, Category = "Spawn")
	float SpawnInterval = 0.2f;
	// 如果自定义的CustomSpawnPoints列表大于0，则用列表中的点按顺序进行生成(可控制生成位置和朝向)，否则在Volume范围内随机生成
	UPROPERTY(EditAnywhere, Category = "Spawn")
	TArray<TSoftObjectPtr<AAISpawnPoint>> CustomSpawnPoints;
	// 是否根据CustomSpawnPoints生成点随机生成，默认是按列表顺序进行生成
	UPROPERTY(EditAnywhere, Category = "Spawn")
	bool bRandCustomSpawnPoint = false;
	// 生成位置不成功的时候最大尝试生成次数
	UPROPERTY(EditAnywhere, Category = "Spawn|AdvancedDisplay")
	int MaxTrySpawnTimeWhenFailed = 3;
	// 生成的时候向上偏移一段来生成，以免太贴地引发其他问题，< 0则表示不干预
	UPROPERTY(EditAnywhere, Category = "Spawn|AdvancedDisplay")
	int FloorOffset = 150.0f; 
	//配置是否强制关闭Volume刷怪
	UPROPERTY(EditAnywhere, Category = "Spawn|AdvancedDisplay")
	bool bForceCloseVolume = false;
	// 是否限制只有Player才能触发trigger
	UPROPERTY(EditAnywhere, Category = "Spawn|AdvancedDisplay")
	bool bOnlyPlayerTrigger = true;
	// 设置生成的AI类型
	UPROPERTY(EditAnywhere, Category = "Spawn|AdvancedDisplay")
	ENeonAISpawnType AISpawnType = ENeonAISpawnType::POI;
	// 是否检测Volume所在的WorldPartition加载完毕
	UPROPERTY(EditAnywhere, Category = "Spawn|AdvancedDisplay")
	bool CheckVolumeAreaWorldPartitionLoaded = false;
	// 是否修改AI的初始bBornOnTheGround属性，<0表示不修改，0表示修改成false，>0表示修改成true
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn|AdvancedDisplay")
	int32 ChangeBornOnTheGround = -1;
	UPROPERTY(Transient)
	bool bSpawnTimerPaused = false;

	// Config Begin
	// 对于一些变量如果希望在打包后的DS里面继续修改，可以将相关变量加上config，注意避免和蓝图可修改变量冲突
	// 对应的配置文件DefaultPVPAI.ini, exp: [/Script/MWOnlineGameRuntime.AISpawnVolume]
	// 小于0则表示未添加对应配置值

	// 配置重载：限制每个volume最大刷怪数量
	UPROPERTY(config, VisibleAnywhere, Category = "AIHatred|Config")
	float ConfigMaxSpawnCnt = -1;

	// 配置变量修改对应变量
	void ConfigVariableOverload();
	// Config End

	virtual void BeginPlay() override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// overlap begin function
	UFUNCTION()
	void OnOverlapBegin(class AActor* OverlappedActor, class AActor* OtherActor);

	// overlap end function
	UFUNCTION()
	void OnOverlapEnd(class AActor* OverlappedActor, class AActor* OtherActor);

	void DoSpawning();

	void ChkSpawn();
	
	bool SpawnOne();

	// 计算合适的生成位置和旋转
	bool CalcSpawnTransform(FVector& OutPos, FRotator& OutRot);
	
	// 初始化自定义的导航点
	void InitCustomNavPoints();

	// volume所在区域的WP是否已经加载好了
	bool IsVolumeAreaWorldPartitionLoaded();
private:
	//bool bSpawned = false;
	uint32 SpawnedCnt = 0;
	FTimerHandle SpawnTimerHandle;
	UPROPERTY(Transient)
	TArray<FAISpawnPointInfo> CustomNavPointsList;
	UPROPERTY(Transient)
	TObjectPtr<class UNeonAISpawnSubsystem> AISpawnSubsystem = nullptr;
	uint32 CustomSpawnPointIndex = 0;
	FGameplayTag CurrentAIAssetTag; // 自定义布点模式下，有可能使用不同的Tag

	bool WorldPartitionAlreadyLoaded = false;
};