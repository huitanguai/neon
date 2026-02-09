// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

//#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/SoftObjectPtr.h"
#include "Tickable.h"
#include "ItemManagerSubsystem.generated.h"

class FSubsystemCollectionBase;
class UObject;
class ANeonItemInteractBase;
class UItemInteractDataBase;
class UInteractActionDataAsset;

UENUM()
enum class ECheckInteractResult : uint8
{
	None,

	// 在可视范围
	InVisible,

	// 在交互范围
	InInteract,
};

USTRUCT()
struct FServerItemInstInfo
{
	GENERATED_BODY()

	//物品ID
	int32 ItemID { -1 };

	//剩余交互次数
	UPROPERTY()
	int32 RemainingTimes{ 1 };

	//道具的位置
	UPROPERTY()
	FVector Position{ 0.f, 0.f, 0.f };

};

USTRUCT()
struct FPlayerItemInteractData
{
	GENERATED_BODY()
public:
	UPROPERTY()
	TMap<int32, TObjectPtr<UItemInteractDataBase>> ItemInteractDates;
};


UCLASS()
class NEONGAME_API UItemManagerSubsystem : public UWorldSubsystem, public FTickableGameObject
{
	GENERATED_BODY()
	
public:

	//~FTickableObjectBase interface
	virtual void Tick(float DeltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual TStatId GetStatId() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	//~End of FTickableObjectBase interface

	static UItemManagerSubsystem* Get(const UObject* WorldContextObject);
public:
	// 增加物品实例
	void AddItemInst(uint32 Guid, ANeonItemInteractBase* ItemInst);

	// 移除物品实例
	void RemoveItemInst(uint32 Guid);

	// 获得物品实例
	ANeonItemInteractBase* GetItemInstance(uint32 Guid);

	// 获得交互物实例
	UFUNCTION(BlueprintCallable)
	ANeonItemInteractBase* GetInteractItemInstance(int64 Guid);

	// 生成实例ID
	uint32 GeneratorInstanceIndex();

	UFUNCTION(BlueprintCallable)
	UItemInteractDataBase* GetItemInteractData(int64 PlayerUID, int32 ConfigID);

	UFUNCTION(BlueprintCallable)
	void SetItemInteractData(int64 PlayerUID, int32 ItemID, UItemInteractDataBase* ItemInteractData);
	
	UFUNCTION(BlueprintCallable)
	bool HasInteractItem();

	void ExcludeLastInteractActor(ANeonItemInteractBase* ItemInst);

	//更新道具网格
	void UpdateItemInstsGrid(uint32 Guid, TWeakObjectPtr<ANeonItemInteractBase> ItemInst, const FVector& OldPos);

	UFUNCTION(BlueprintCallable)
	UInteractActionDataAsset* GetCacheInteractActionDA();
private:

	void DoCheckOverlap();

	void DoSelectInteract();

	// 添加道具实例到网格
	void AddItemInstToGrid(uint32 Guid, TWeakObjectPtr<ANeonItemInteractBase> ItemInst);

	// 添加道具信息到网格（后续服务器使用）
	void AddItemInstInfoToGrid(uint32 Guid);

	// 添加道具实例到网格
	void RemoveItemInstFromGrid(uint32 Guid);

	// 添加道具实例到网格（后续服务器使用）
	void RemoveItemInstInfoFromGrid(uint32 Guid);

	//地图坐标转换为网格坐标
	FIntVector2 GetGridCoordinate(const FVector& WorldLocation);

	// 获取玩家所在位置的9宫格的所有道具实列
	TArray<TWeakObjectPtr<ANeonItemInteractBase>> GetItemInstsInAroundGrids(const FVector& Pos);

	//清理道具空闲网格
	void CleanEmptyGrids();

	//获取道具辐射范围（用来处理边界问题和道具可视范围大于网格尺寸的问题）
	float GetItemInstRadiationRange(TWeakObjectPtr<ANeonItemInteractBase> ItemInst);

	//网格数据（服务器动态创建交互道具的时候使用）
	//UPROPERTY()
	TMap<FIntVector2, TArray<TWeakObjectPtr<ANeonItemInteractBase>>> ItemInstGridMap;

	// 每个网格的边长大小（单位：厘米）
	float GridSize{ 2000.f };

	// tick间隔
	float TickInterval{ 0.5 };

	// tick余量
	float TickRemaining{ 0.5 };

	// 清理间隔
	float CleanInterval{ 30.f };

	// 清理间隔余量
	float CleanRemaining{ 30.f };

	//道具实列映射表（后续只有客户端有）
	//UPROPERTY()
	TMap<uint32, TWeakObjectPtr<ANeonItemInteractBase>> ItemInstMap;
	
	//生成器
	uint32 InstanceIndexGenerator{0};

	// 后续服务器没有道具Actor，这里保存交互道具信息
	TMap<uint32, FServerItemInstInfo> ServerItemInstMap;

	// 道具交互数据（部分道具需要数据记录的则放进来，其他的无需放进来）
	UPROPERTY()
	TMap<int64, FPlayerItemInteractData> PlayerItemInteractDates;  //key:PlayerUID 

	// 上一次网格坐标（可以处理玩家跨网格、同图传送、闪现的问题）
	FIntVector2 LocalPlayerLastCenterGrid = FIntVector2::NoneValue;

	TArray<TWeakObjectPtr<ANeonItemInteractBase>> InteractList;

	TWeakObjectPtr<ANeonItemInteractBase> LastInteractActor{ nullptr };

	int32 InteracTraversalSkipFrame{ 0x00000001 };

	TWeakObjectPtr<UInteractActionDataAsset> CacheInteractAction{ nullptr };
};
