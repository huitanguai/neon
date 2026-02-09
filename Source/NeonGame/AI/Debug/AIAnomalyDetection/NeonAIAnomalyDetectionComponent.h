// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NeonAIAnomalyDetectionComponent.generated.h"

class UNeonAIAnomalyDetectionUserWidget;
class ACharacter;
class UBTTaskNode;
class UNeonAIBehaviorTreeBaseComponent;

UENUM(BlueprintType)
enum class ENeonAIAnomalyType : uint8
{
	ExecutableBTTask,
	Navigation,
	MoveTo,
	BTTaskTimeout,
};

USTRUCT()
struct FNeonAIAnomalyDetectionTaskData
{
	GENERATED_BODY()

	FNeonAIAnomalyDetectionTaskData()
	{
		TaskExecuteTime = 0.f;
		TaskUniqueID = 0;
	}

	struct Predicate
	{
		uint32 TaskUniqueID;

		Predicate(uint32 InTaskExecuteTimeIn) : TaskUniqueID(InTaskExecuteTimeIn) {}

		bool operator()(const FNeonAIAnomalyDetectionTaskData& TaskData) const
		{
			return TaskUniqueID == TaskData.TaskUniqueID;
		}
	};
	
	/** 任务的唯一ID */
	uint32 TaskUniqueID;
	/** 任务执行时间 */
	float TaskExecuteTime;
	/** 任务的名字 */
	FName TaskName;
	/** 节点名字 */
	FName NodeName;
	/** 超时异常事件定时器句柄 */
	FTimerHandle AnomalyEvent_TimerHandle;
};

/**
 * AI异常检测组件
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonAIAnomalyDetectionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UNeonAIAnomalyDetectionComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** BT任务执行，开始检测 */
	UFUNCTION()
	void OnExecuteBTTask(UBTTaskNode* TaskNode);
	/** BT任务退出，结束检测 */
	UFUNCTION()
	void OnEndBTTask(UBTTaskNode* TaskNode, bool bFinished);
	
public:
	/** 检查有没有可执行BT任务 */
	void CheckExecutableBTTask();
	/** 检测导航是否有效 */
	void CheckNavigationAvailability(float DeltaTime);
	/** 检测角色在MoveTo期间位置变化 */
	void CheckMoveToLocationChange();
	
	/** 检查移动距离是否异常 */
	void CheckMoveToDistance();
protected:
	/** 超时BT任务异常触发 */
	void OnBTTaskTimeout(FNeonAIAnomalyDetectionTaskData TaskData);
	/** 清除每秒检测数据 */
	void OnCleanupDetectionData();

public:	
	/** 上传异常数据 */
	void ReportAbnormalInformation(FString MonsterName, FString AbnormalType, FString ReportString);

public:
	UFUNCTION(NetMulticast, Reliable)
	void MulticastShowAbnormal(ENeonAIAnomalyType Type, const FString& MonsterName, const FString& AbnormalTypeString, const FString& ReportString);
	UFUNCTION(NetMulticast, Reliable)
	void MulticastRemoveAbnormalByType(ENeonAIAnomalyType Type);
	
public:
	/** 设置启用AI的异常检测 */
	UFUNCTION(BlueprintCallable)
	static void SetEnableAnomalyDetection(bool bEnable);

	/** 获取启用AI的异常检测 */
	UFUNCTION(BlueprintPure)
	static bool GetEnableAnomalyDetection() { return UNeonAIAnomalyDetectionComponent::EnableAnomalyDetection; }
	
	/** 设置启用AI的异常检测的显示UI */
	UFUNCTION(BlueprintCallable)
	static void SetEnableAnomalyDetectionUI(bool bEnable);

	/** 获取启用AI的异常检测 */
	UFUNCTION(BlueprintPure)
	static bool GetEnableAnomalyDetectionUI() { return UNeonAIAnomalyDetectionComponent::EnableAnomalyDetectionUI; }
	
	/** 如果为真，则启用AI的异常检测，会被GM命令进行修改 */
	static bool EnableAnomalyDetection;

	/** 如果为真，则启用AI的移除检测的显示UI，会被GM命令进行修改 */
	static bool EnableAnomalyDetectionUI;
	
protected:
	/** 根据检测频率超过异常任务的最大计数，超过最大计数触发异常  */
	UPROPERTY(EditDefaultsOnly, Category = "Config")
	int32 MaxTriggeredAbnormalTaskCount;

	/** 在MoveTo期间，根据检测频率移动距离没有超过该值触发异常 */
	UPROPERTY(EditDefaultsOnly, Category = "Config")
	float AbnormalMovementMaxDistance;

	/** 任务超时检测时间 */
	UPROPERTY(EditDefaultsOnly, Category = "Config")
	float AbnormalTaskTimeout;
	
	/** 检测异常的频率时间 */
	UPROPERTY(EditDefaultsOnly, Category = "Config")
	float AbnormalDetectTimeFrequency;

	/** 导航体异常检测添加大小 */
	UPROPERTY(EditDefaultsOnly, Category = "Config")
	FVector NavigationDetectionAddExtent;
	
private:
	UPROPERTY()
	TObjectPtr<ACharacter> OwnerCharacter;
	
	UPROPERTY()
	TObjectPtr<UNeonAIBehaviorTreeBaseComponent> BehaviorTreeComponent;

	UPROPERTY()
	TObjectPtr<UNeonAIAnomalyDetectionUserWidget> AIAnomalyDetectionUserWidget;
	
	/** 处理异常检测任务数据 */
	TArray<FNeonAIAnomalyDetectionTaskData> TaskDatas;

	/** BT任务无效次数计数 */
	int32 CountInvalidBTTasks;

	/** 每秒累计移动距离 */
	float AccumulatedMovementDistance;

	/** 上一次角色移动位置 */
	FVector LastLocation;

	/** MoveTo检测移动距离的定时器句柄 */
	FTimerHandle MoveToCheck_TimerHandle;
	
	/** 记录是否已经触发异常 */
	TMap<ENeonAIAnomalyType, bool> TriggeringAbnormalDatas;
};
