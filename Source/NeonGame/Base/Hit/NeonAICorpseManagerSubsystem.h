// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Base/Hit/NeonHitCommon.h"
#include "NeonAICorpseManagerSubsystem.generated.h"

// 前向声明
class ANeonDismemberPart;

// 尸体信息结构体
USTRUCT(BlueprintType)
struct FNeonAICorpseInfo
{
	GENERATED_BODY()

	// 死亡AI角色的弱引用
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<AActor> CorpseActor = nullptr;

	// HitReactionComponent的弱引用
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<UHitReactionComponent> HitReactionComponent = nullptr;

	// 死亡时的位置
	UPROPERTY(BlueprintReadOnly)
	FVector DeathLocation = FVector::ZeroVector;

	// 死亡时间戳（世界时间）
	UPROPERTY(BlueprintReadOnly)
	double DeathTimestamp = 0.0;

	// 死亡时的状态信息（可以扩展存储更多信息）
	UPROPERTY(BlueprintReadOnly)
	FString CorpseStateInfo = TEXT("");

	FNeonAICorpseInfo()
		: DeathTimestamp(0.0)
	{
	}

	FNeonAICorpseInfo(AActor* InActor, UHitReactionComponent* InComponent, const FVector& InLocation, double InTimestamp)
		: CorpseActor(InActor)
		, HitReactionComponent(InComponent)
		, DeathLocation(InLocation)
		, DeathTimestamp(InTimestamp)
	{
	}

	// 检查是否有效
	bool IsValid() const
	{
		return CorpseActor.IsValid() && HitReactionComponent.IsValid();
	}
};

// 残肢信息结构体
USTRUCT(BlueprintType)
struct FNeonDismemberPartInfo
{
	GENERATED_BODY()

	// 残肢Actor的弱引用
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<ANeonDismemberPart> DismemberPartActor = nullptr;

	// 关联的HitReactionComponent的弱引用（用于查找主体尸体）
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<UHitReactionComponent> AssociatedHitReactionComponent = nullptr;

	// 生成时的位置
	UPROPERTY(BlueprintReadOnly)
	FVector SpawnLocation = FVector::ZeroVector;

	// 生成时间戳（世界时间）
	UPROPERTY(BlueprintReadOnly)
	double SpawnTimestamp = 0.0;

	// 残肢类型
	UPROPERTY(BlueprintReadOnly)
	EDismemberPartType DismemberPartType = EDismemberPartType::Part;

	FNeonDismemberPartInfo();

	FNeonDismemberPartInfo(ANeonDismemberPart* InActor, UHitReactionComponent* InComponent, const FVector& InLocation, double InTimestamp, EDismemberPartType InType);

	// 检查是否有效
	bool IsValid() const
	{
		return DismemberPartActor.IsValid();
	}
};

/**
 * AI角色尸体管理子系统
 * 负责管理AI角色死亡后的尸体和残肢，监听死亡事件，并在达到上限时自动清理
 * 
 * 
 * TODO ：： 未来实现优先级方法直接从管理器解藕出来、以方便添加更多的优先级判断函数、最好用AngelScript脚本来实现、因为条件经常会变化
 * 正式使用的时候需要把现有的尸体定时自动销毁给关闭、否则尸体管理器不会一直发挥作用、尸体总是不会过多的残留在场景里、除非瞬间大量的敌人死亡
 * 改进建议： 其实这个可以放在服务端上跑、最关键的一个逻辑就是计算玩家的距离、这个在服务端的话不会像客户端本身存在一个固定的玩家与尸体的距离、
 * 所以在服务端我建议直接遍历所有的玩家、在遍历所有的玩家然后这几个点取一个几何中心的值、再用这个值取代原来客户端当前玩家的距离、如此去计算玩家群的最远距离
 * 
 * 重构建议：可以在时间充裕的情况把FNeonDismemberPartInfo和FNeonAICorpseInfo统一起来一个逻辑、只存AActor、或者用泛型模版、简化不同对象管理需要分别注册的问题
 */
UCLASS()
class NEONGAME_API UNeonAICorpseManagerSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// USubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/**
	 * 注册AI角色尸体
	 * @param CorpseActor 死亡的AI角色
	 * @param HitReactionComponent 受击组件
	 */
	UFUNCTION(BlueprintCallable, Category = "AI Corpse Manager")
	void RegisterCorpse(AActor* CorpseActor, UHitReactionComponent* HitReactionComponent);

	/**
	 * 移除AI角色尸体
	 * @param HitReactionComponent 受击组件
	 */
	UFUNCTION(BlueprintCallable, Category = "AI Corpse Manager")
	void UnregisterCorpse(UHitReactionComponent* HitReactionComponent);

	/**
	 * 获取当前尸体数量
	 */
	UFUNCTION(BlueprintPure, Category = "AI Corpse Manager")
	int32 GetCorpseCount() const { return CorpseList.Num(); }

	/**
	 * 获取最大尸体数量上限（从设置中读取）
	 */
	UFUNCTION(BlueprintPure, Category = "AI Corpse Manager")
	int32 GetMaxCorpseCount() const;

	/**
	 * 检查尸体管理器是否启用
	 */
	UFUNCTION(BlueprintPure, Category = "AI Corpse Manager")
	bool IsCorpseManagerEnabled() const;

	/**
	 * 清理所有尸体
	 */
	UFUNCTION(BlueprintCallable, Category = "AI Corpse Manager")
	void ClearAllCorpses();

	/**
	 * 注册残肢
	 * @param DismemberPart 残肢Actor
	 * @param AssociatedHitReactionComponent 关联的受击组件（可选，用于关联主体尸体）
	 */
	UFUNCTION(BlueprintCallable, Category = "AI Corpse Manager")
	void RegisterDismemberPart(ANeonDismemberPart* DismemberPart, UHitReactionComponent* AssociatedHitReactionComponent = nullptr);

	/**
	 * 移除残肢
	 * @param DismemberPart 残肢Actor
	 */
	UFUNCTION(BlueprintCallable, Category = "AI Corpse Manager")
	void UnregisterDismemberPart(ANeonDismemberPart* DismemberPart);

	/**
	 * 获取当前残肢数量
	 */
	UFUNCTION(BlueprintPure, Category = "AI Corpse Manager")
	int32 GetDismemberPartCount() const { return DismemberPartList.Num(); }

	/**
	 * 获取当前总数量（尸体+残肢）
	 */
	UFUNCTION(BlueprintPure, Category = "AI Corpse Manager")
	int32 GetTotalCount() const { return CorpseList.Num() + DismemberPartList.Num(); }

	/**
	 * 清理所有残肢
	 */
	UFUNCTION(BlueprintCallable, Category = "AI Corpse Manager")
	void ClearAllDismemberParts();

	/**
	 * 获取子系统实例
	 */
	static UNeonAICorpseManagerSubsystem* Get(const UObject* WorldContextObject);

protected:
	/**
	 * 检查并清理超出上限的尸体
	 */
	void CheckAndCleanupCorpses();

	/**
	 * 销毁指定的尸体
	 */
	void DestroyCorpse(const FNeonAICorpseInfo& CorpseInfo);

	/**
	 * 获取玩家位置（用于计算距离）
	 */
	FVector GetPlayerLocation() const;

	/**
	 * 查找需要清理的尸体（优先距离，其次时间）
	 * @return 需要清理的尸体索引，如果不需要清理返回-1
	 */
	int32 FindCorpseToCleanup() const;

	/**
	 * 检查并清理超出上限的残肢
	 */
	void CheckAndCleanupDismemberParts();

	/**
	 * 销毁指定的残肢
	 */
	void DestroyDismemberPart(const FNeonDismemberPartInfo& DismemberPartInfo);

	/**
	 * 查找需要清理的残肢（优先距离，其次时间）
	 * @return 需要清理的残肢索引，如果不需要清理返回-1
	 */
	int32 FindDismemberPartToCleanup() const;

private:
	// 尸体列表
	UPROPERTY()
	TArray<FNeonAICorpseInfo> CorpseList;

	// 用于快速查找的映射表（HitReactionComponent -> 索引）
	UPROPERTY()
	TMap<TWeakObjectPtr<UHitReactionComponent>, int32> CorpseIndexMap;

	// 残肢列表
	UPROPERTY()
	TArray<FNeonDismemberPartInfo> DismemberPartList;

	// 用于快速查找的映射表（DismemberPart -> 索引）
	UPROPERTY()
	TMap<TWeakObjectPtr<ANeonDismemberPart>, int32> DismemberPartIndexMap;
};

