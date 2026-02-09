#pragma once

#include "CoreMinimal.h"
#include "Base/Teams/NeonTeamAgentBase.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "NeonSkillElectricFence.generated.h"


class USkeletalMeshComponent;
class UNiagaraComponent;
class UNiagaraSystem;
class USphereComponent;
class ANeonSkillElectricFence;
class UNeonStageMissileDataAsset;


// 电塔状态
UENUM(BlueprintType)
enum class EElecTowerState : uint8
{
	Ready   UMETA(DisplayName = "就绪"),
	Landing UMETA(DisplayName = "降落"),
	Landed  UMETA(DisplayName = "着陆"),
	Linking  UMETA(DisplayName = "连接")
};

USTRUCT()
struct FElecTowerStateItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY()
	int32 TowerIndex;

	UPROPERTY()
	EElecTowerState State;

	// 构造函数
	FElecTowerStateItem(int32 InTowerIndex=INDEX_NONE, EElecTowerState InState=EElecTowerState::Ready)
		: TowerIndex(InTowerIndex), State(InState)
	{
	}

	// FindByKey/IndexOfByKey 便于在TArray查找
	inline bool operator==(int32 InTowerIndex) const
	{
		return TowerIndex == InTowerIndex;
	}
};

USTRUCT()
struct FElecTowerStateArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FElecTowerStateItem> Items;

	UPROPERTY(NotReplicated)
	TObjectPtr<AActor> OwnerActor;

	friend ANeonSkillElectricFence;

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FElecTowerStateItem>(Items, DeltaParms, *this);
	}

	void SetOwnerActor(AActor* InOwner)
	{
		OwnerActor = InOwner;
	}

	//~FFastArraySerializer contract
	void PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize);
	void PreReplicatedRemove(const TArrayView<int32> RemovedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32> ChangedIndices, int32 FinalSize);
	//~End of FFastArraySerializer contract

	/** 检查所有电塔的状态 */
	bool CheckAllTowerState(EElecTowerState InStatus);
};

template<>
struct TStructOpsTypeTraits<FElecTowerStateArray> : public TStructOpsTypeTraitsBase2<FElecTowerStateArray>
{
	enum { WithNetDeltaSerializer = true };
};


/** 广域电网 基类 */
UCLASS()
class NEONGAME_API ANeonSkillElectricFence : public ANeonTeamAgentBase
{
	GENERATED_BODY()

public:
	ANeonSkillElectricFence();

	FGameplayMessageListenerHandle LaunchEventHandle;

	//~AActor interface
	virtual void Tick(float DeltaTime) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	//~End of AActor interface

#pragma region Config
	/** 导弹飞行配置DA */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TObjectPtr<UNeonStageMissileDataAsset> MissileConfig;
#pragma endregion

public:
#pragma region Replicate
	// 电塔导弹数组
	UPROPERTY(Replicated)
	TArray<TWeakObjectPtr<AActor>> ElecMissiles;

	// 电塔导弹状态
	UPROPERTY(ReplicatedUsing=OnRep_ElecTowerStates)
	TArray<EElecTowerState> ElecTowerStates;
#pragma endregion

#pragma region Landing
	/** 更新电塔位置 广播 外部调用 */
	UFUNCTION(NetMulticast, Reliable)
	void UpdateElecTower(FTransform Location, int32 Index, bool bVisable=true);

	/** 设置电塔状态  外部调用*/
	UFUNCTION()
	void SetTrailEffect(int32 Index, EElecTowerState InTowerStatus);
#pragma endregion

#pragma region AS Implementation
public:
	/** 初始化检测盒 由AS实现 DS与Client均会被使用*/
	UFUNCTION(BlueprintImplementableEvent)
	void InitDeteCapsule();
#pragma endregion

	/** 客户端刷新电塔表现状态 */
	UFUNCTION()
	void RefreshTowerShow(int32 Index, EElecTowerState InTowerStatus);

	/** 获取电塔骨骼 */
	UFUNCTION(BlueprintCallable)
	USkeletalMeshComponent* GetMeshCompByIndex(int32 Index);

	UFUNCTION(BlueprintCallable)
	void CacheMissileInst(AActor* MissileInst, int32 MissileIndex);
	

	// 仅在权威端监听
	UFUNCTION()
	void OnLaunchEvent(FGameplayTag Channel, const FMissileLaunchEvent& Payload);

	UFUNCTION()
	void OnRep_ElecTowerStates();

	/** 回收电网导弹 */
	UFUNCTION(BlueprintCallable)
	void RecycleElecMissile();
	UFUNCTION(BlueprintCallable)
	void GetElecMissiles(TArray<AActor*>& OutMissiles) const; 

private:
	bool CheckAllTowerState(EElecTowerState InState);

};
