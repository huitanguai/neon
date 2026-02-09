// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Engine/PostProcessVolume.h"
#include "Materials/MaterialInstance.h"
#include "Curves/CurveFloat.h"
#include "PostProcessMaterialsData.h"
#include "NeonPostProcessSubsystem.generated.h"

USTRUCT(BlueprintType)
struct NEONGAME_API FPostProcessMission : public FPostProcessMissionInfo
{
	GENERATED_USTRUCT_BODY()


public:
	/** 材质索引 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int32 Index = INDEX_NONE;
	/** 自己的索引 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int32 SelfIndex = INDEX_NONE;
	/** 效果是否开启 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool IsEnable = true;
	/** 已执行时间 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	float CurrentTime = 0.0f;
	/** 当前权重 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	float CurrentWeight = 0.0f;

public:
	FPostProcessMission() {};
	explicit FPostProcessMission(const FPostProcessMissionInfo& Info);
};

UCLASS(Blueprintable, BlueprintType, DisplayName = "GlobalPostProcessManager")
class NEONGAME_API UNeonPostProcessSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	// Sets default values for this actor's properties
	UNeonPostProcessSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return !IsTemplate(); }
	virtual TStatId GetStatId() const override;

public:
	// 全局后处理体积
	UPROPERTY()
	TObjectPtr<APostProcessVolume> GlobalPostProcessVolume;
	// 任务列表
	UPROPERTY(EditAnywhere, meta = (TitleProperty = "{Material}"))
	TArray<FPostProcessMission> Missions;
	
private:
	
	// 后处理体积中的材质队列
	TArray<FWeightedBlendable>* PPMaterials;

public:
#pragma region 材质队列相关函数
	// 创建并配置后处理体积
	void CreatePostProcessVolume();
	// 查找材质在队列中的索引
	int32 FindMaterialIndex(UMaterialInstance* Material) const;
	// 检验索引是否有效且不为空
	bool IsValidIndex(int32 Index) const;

	// 通过索引设置材质权重
	UFUNCTION()
	bool SetWeightByIndex(int32 Index, float InWeight, bool bDynamic) const;
	// 通过索引获取材质权重
	UFUNCTION()
	float GetWeightByIndex(int32 Index) const;
	// 将材质添加进队列
	UFUNCTION()
	int32 AddMaterial(UMaterialInstance* Material = nullptr, float InWeight = 0.0f, int32 Priority = -1) const;
#pragma endregion

#pragma region 任务队列相关函数
	// 删除任务
	UFUNCTION()
	bool DeleteMission(int32 Index);
	// 执行任务
	UFUNCTION()
	bool ExecuteMissions(float DeltaTime);
	// 竞争任务
	UFUNCTION()
	int32 CompeteMission(const FPostProcessMissionInfo& Origin, int32 Index);

	// 更新是否执行
	UFUNCTION()
	bool UpdateIsEnable(const FPostProcessMission& Data) const;
	
	// 查找任务索引
	UFUNCTION()
	static int32 FindMissionIndexByMaterial(UMaterialInstance* Material, TArray<FPostProcessMission>& TargetList);
	// 新增任务
	UFUNCTION()
	static int32 NewMission(FPostProcessMission MissionInfo, TArray<FPostProcessMission>& TargetList);
	// 更新时间权重
	UFUNCTION()
	static void UpdateCurrentTimeAndWeight(FPostProcessMission& Data, float DeltaTime);
	// 重启任务
	UFUNCTION()
	static bool RestartMissionByIndex(int32 Index, float StartWeight, TArray<FPostProcessMission>& TargetList);
	// 派发任务
	UFUNCTION()
	static int32 PassMission(FPostProcessMissionInfo Origin, TArray<FPostProcessMission>& TargetList);
#pragma endregion

#pragma region 男士官

public:
	UFUNCTION(BlueprintCallable)
	void AddScanMaterial(UMaterialInterface* Material, AActor* Target, float InDuration = 1.f);
	
protected:
	float ProgressValue = 0.f;
	float StartTime = -1.f;
	float CurrentTime = -1.f;
	float Duration = 0.f;
	AActor* TargetActor = nullptr;
	FWeightedBlendable ScanBlendable;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PlayerLocationPPMaterial;
	void TickScanMaterial(float DeltaTime);
	void RemovePlayerLocationPostProcess();

#pragma endregion
};
