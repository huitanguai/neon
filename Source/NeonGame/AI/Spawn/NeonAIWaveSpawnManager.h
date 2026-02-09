// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Delegates/DelegateCombinations.h"
#include "GameplayTagContainer.h"
#include "NeonAIWaveSpawnManager.generated.h"


class APawn;
class AAIController;
class UBehaviorTree;
class UNavigationSystemV1;
class ACharacter;

USTRUCT(BlueprintType)
struct NEONGAME_API FAISpawnData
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
	// AI 生成数量
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = "0", UIMin = "0"))
	int32 SpawnCount = 1;
};

USTRUCT(BlueprintType)
struct NEONGAME_API FAIWaveSpawnData
{
	GENERATED_BODY()

	// AI Spawn Wave Data
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WaveSpawn")
	TArray<FAISpawnData> AISpawnDataList;

	// 下一轮生成间隔时间(s)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WaveSpawn", meta = (ClampMin = "0.1",  UIMin = "0.1"))
	float NextWaveDelayTime = 15.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWaveSpawnManagerStart);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWaveSpawnManagerEnd, int32, SpawnTotalCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAllSpawnedAIDead, int32, SpawnTotalCount);

UCLASS()
class NEONGAME_API ANeonAIWaveSpawnManager : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ANeonAIWaveSpawnManager();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// 开启WaveSpawnManager计时器
	UFUNCTION(BlueprintCallable, Category = "WaveSpawn", DisplayName = "WaveSpawnManagerStart", meta = (WorldContext = "WorldContextObject"))
	void WaveSpawnManagerStart();

	// 关闭WaveSpawnManager，让其不再继续刷AI
	UFUNCTION(BlueprintCallable, Category = "WaveSpawn", DisplayName = "WaveSpawnManagerStop", meta = (WorldContext = "WorldContextObject"))
	void WaveSpawnManagerStop();

	UPROPERTY(BlueprintAssignable, Category = "WaveSpawn")
	FWaveSpawnManagerStart OnSpawnManagerStart;

	UPROPERTY(BlueprintAssignable, Category = "WaveSpawn")
	FWaveSpawnManagerEnd OnSpawnManagerEnd;

	UPROPERTY(BlueprintAssignable, Category = "WaveSpawn")
	FAllSpawnedAIDead OnAllSpawnedAIDead;
protected:
	// 波次具体生成函数
	void InternalWaveSpawn(const FAIWaveSpawnData& WaveSpawnData);
	bool GetRandomSpawnPoint(UNavigationSystemV1* NavSys, ACharacter* Player, FTransform& OutTransform);

	UFUNCTION()
	void OnSpawnedAIDead(ACharacter* Character);

	// AI 生成数据配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WaveSpawn")
	TArray<FAIWaveSpawnData> AIWaveSpawnDataList;
	
	// 当前场景中最大存活AI个数限制，避免重复刷太多
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WaveSpawn", meta = (ClampMin = "1", UIMin = "1"))
	int32 MaxAliveAILimit = 100;

	// 是否在BeginPlay的时候就开始计时器(一般默认在收到特定事件通知后，再开启比较合适)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WaveSpawn")
	bool WaveStartWhenBeginPlay = false;

	// 计时器开始后，多久开始第一波刷新
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WaveSpawn", meta = (ClampMin = "0", UIMin = "0"))
	float DelayForFirstSpawn = 5.0f;

	// 在随机某个玩家周围的多大半径范围内生成(cm)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WaveSpawn")
	float SpawnRadius = 5000.0f;

	// 击杀多少AI后游戏结束，如果<=0，则默认把生成的多波怪都击杀后，发送结束通知
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WaveSpawn", meta = (ClampMin = "0", UIMin = "0"))
	int32 RequireKillAICount = 0;

	// 发送结束消息时的MessageTag
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WaveSpawn")
	FGameplayTag MissionEndGameplayTag;

	// Reachable Point 随机时最大尝试次数(GetRandomReachablePointInRadius)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WaveSpawn|Advanced", meta = (ClampMin = "1", UIMin = "1"))
	int32 ReachablePointRandomTimes = 3;

	// Reachable Point 找不到时尝试随机导航点的最大次数(GetRandomPointInNavigableRadius)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WaveSpawn|Advanced", meta = (ClampMin = "1", UIMin = "1"))
	int32 NavigationPointRandomTimes = 3;

	// 是否修改AI的初始bBornOnTheGround属性，<0表示不修改，0表示修改成false，>0表示修改成true
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WaveSpawn|Advanced")
	int32 ChangeBornOnTheGround = -1;

	// 是否在生成的时候先将对象隐藏
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WaveSpawn")
	bool HideTargetWhenSpawn = false;

	// 是否按配置的波次循环刷怪
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WaveSpawn")
	bool IsSpawningInWavesCycle = false;

	// 是否在任务完成的时候清理掉残留的AI
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WaveSpawn")
	bool ClearRemainingAIWhenMissionEnd = false;

	float TimeCount = 0.0f; // 计时器
	int WaveIndex = -1; // 第几波AI
	bool IsStop = true; // 是否强制停止
	int32 SpawnTotalCount = 0; // 当前生成的数量
	int32 SpawnAIKilledCount = 0; // 当前生成的AI被击杀的数量

	// AISpawn系统
	UPROPERTY(Transient)
	TObjectPtr<class UNeonAISpawnSubsystem> AISpawnSubsystem = nullptr;

	// 缓存由此生成器生成的AI，用来在重新开始的时候清理残留
	UPROPERTY(Transient)
	TSet<TObjectPtr<APawn>> SpawnedAICharacters;
};
