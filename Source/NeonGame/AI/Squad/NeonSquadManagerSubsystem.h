#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonSquadController.h"
#include "NeonSquadManagerSubsystem.generated.h"

class ANeonSquadStateReplicator;
class UNeonAISquadConfigDataAsset;

/**
 * 小队系统的全局大脑。
 * 管理 SquadControllers 的生命周期并处理全局事件。
 */
UCLASS()
class UNeonSquadManagerSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	virtual void Initialize(FSubsystemCollectionBase &Collection) override;
	virtual void OnWorldBeginPlay(UWorld &InWorld) override;
	virtual void Deinitialize() override;

	// --- API ---

	// 使用给定成员创建一个新小队。返回 SquadID。
	UFUNCTION(BlueprintCallable, Category = "Neon|Squad", meta = (AuthorityOnly))
	int32 CreateSquad(const TArray<AActor*>& Members);

	// 使用 Squad 模板标签创建小队。配置通过 DataRegistry 行解析得到。
	UFUNCTION(BlueprintCallable, Category = "Neon|Squad", meta = (AuthorityOnly))
	int32 CreateSquadWithTemplateTag(const TArray<AActor*>& Members, FGameplayTag SquadTemplateTag);

	// 将新成员加入已存在的小队。
	UFUNCTION(BlueprintCallable, Category = "Neon|Squad", meta = (AuthorityOnly))
	int32 AddMembersToSquad(int32 SquadID, const TArray<AActor*>& Members);

	// 从小队移除成员。
	UFUNCTION(BlueprintCallable, Category = "Neon|Squad", meta = (AuthorityOnly))
	void RemoveMemberFromSquad(int32 SquadID, AActor* Member);

	// 解散小队，清理数据和控制器。
	UFUNCTION(BlueprintCallable, Category = "Neon|Squad", meta = (AuthorityOnly))
	void DisbandSquad(int32 SquadID);

	// 通过 ID 查找小队控制器的辅助函数
	UFUNCTION(BlueprintCallable, Category = "Neon|Squad")
	UNeonSquadController* GetSquadController(int32 SquadID) const;

	// 查找 Actor 所属小队的辅助函数
	UFUNCTION(BlueprintCallable, Category = "Neon|Squad")
	int32 GetSquadIDForActor(AActor* Actor) const;

	// 检查 Actor 是否在指定小队中
	UFUNCTION(BlueprintCallable, Category = "Neon|Squad")
	bool IsActorInSquad(AActor* Actor) const;

	// 检查 Actor 是否是小队的领导者
	UFUNCTION(BlueprintCallable, Category = "Neon|Squad")
	bool IsActorSquadLeader(AActor* Actor) const;

	// 检查小队成员是否基本到位
	UFUNCTION(BlueprintCallable, Category = "Neon|Squad")
	bool AreSquadMembersInFormation(int32 SquadID, float DistanceTolerance = -1.0f, float SpeedTolerance = -1.0f) const;

	static UNeonSquadManagerSubsystem* Get(UObject* WorldContextObject);

private:
	// SquadID 到 Controller 对象的映射
	UPROPERTY()
	TMap<int32, TObjectPtr<UNeonSquadController>> ActiveSquads;

	// 网络 Replicator 代理
	UPROPERTY()
	TObjectPtr<ANeonSquadStateReplicator> Replicator = nullptr;

	// 简单的 ID 计数器
	int32 NextSquadID = 1;

	// 生成 Replicator 的辅助函数
	void SpawnReplicator();

	// 通过模板 Tag 解析 Squad 配置资产；失败返回 nullptr。
	const UNeonAISquadConfigDataAsset* ResolveSquadConfigByTemplateTag(const FGameplayTag& SquadTemplateTag) const;
};
