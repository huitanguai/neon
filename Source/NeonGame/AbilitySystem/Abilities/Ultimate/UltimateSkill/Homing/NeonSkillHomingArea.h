#pragma once

#include "CoreMinimal.h"
#include "Base/Teams/NeonTeamAgentBase.h"
#include "Engine/HitResult.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "NeonSkillHomingArea.generated.h"


class UNeonSkillHomingAreaConfig;
class UNeonStageMissileDataAsset;
class UCapsuleComponent;


/** 自动索敌区域内的目标信息 */
USTRUCT(BlueprintType)
struct NEONGAME_API FHomingAreaTargetData
{
	GENERATED_BODY()

	/** 子弹入射点, 位置应在领域介质面之上 */
	UPROPERTY(BlueprintReadWrite)
	FVector IncidentPoint = FVector::ZeroVector;

	/** 怪物位置 */
	UPROPERTY(BlueprintReadWrite)
	FVector MonsterPosition = FVector::ZeroVector;

	/** 怪物对象指针 */
	UPROPERTY(BlueprintReadWrite)
	TWeakObjectPtr<AActor> MonsterInst;
	
	UPROPERTY(BlueprintReadWrite)
	int32 SocketIndex = -1;
};



USTRUCT(BlueprintType)
struct FSkillHomingAreaHitDatItem : public FFastArraySerializerItem
{
	GENERATED_BODY()
public:	
	UPROPERTY(BlueprintReadWrite)
	FHitResult HitResult;
	UPROPERTY(BlueprintReadWrite)
	bool IsJumpingHit;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSkillHomingAreaHitDataEvent,const FSkillHomingAreaHitDatItem&,EventHitData);
USTRUCT()
struct FSkillHomingAreaHitDatArray : public FFastArraySerializer
{
	GENERATED_BODY()
public:
	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FSkillHomingAreaHitDatItem>(AllHitData, DeltaParms, *this);
	}
	
	UPROPERTY()
	TArray<FSkillHomingAreaHitDatItem> AllHitData;
	
	UPROPERTY()
	FOnSkillHomingAreaHitDataEvent EventHitDataAdd;

	
	void PostReplicatedAdd(const TArrayView<int32> AddedIndices, int32 FinalSize);
};

template<>
struct TStructOpsTypeTraits<FSkillHomingAreaHitDatArray> : public TStructOpsTypeTraitsBase2<FSkillHomingAreaHitDatArray>
{
	enum { WithNetDeltaSerializer = true };
};


/** 自动索敌区域基类 */
UCLASS()
class NEONGAME_API ANeonSkillHomingArea : public ANeonTeamAgentBase
{
	GENERATED_BODY()

public:
	ANeonSkillHomingArea();

	FGameplayMessageListenerHandle LaunchEventHandle;

	//~AActor interface
	virtual void Tick(float DeltaTime) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	//~End of AActor interface

protected:
	// 碰撞胶囊体
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UCapsuleComponent> CollisionCapsule;

public:
	UFUNCTION(BlueprintCallable)
	void CacheMissileInst(AActor* MissileInst);

	UFUNCTION(BlueprintCallable)
	void OnLaunchEvent(FGameplayTag Channel, const FMissileLaunchEvent& Payload);

	
	UFUNCTION()
	void OnStateChanged();

	/** 脚本钩子函数 */
	UFUNCTION(BlueprintImplementableEvent)
	void ScriptOnMissileLanded();

	UFUNCTION(BlueprintImplementableEvent)
	void OnHitDataItemAdded(const FSkillHomingAreaHitDatItem& EventHitData);
	
	UFUNCTION(BlueprintPure)
	bool CanDrawDebug()const;
	
	
	UFUNCTION(BlueprintCallable)
	void AddHitDataToRep(FSkillHomingAreaHitDatItem HitData);
	
	
#pragma region Config
public:
	/** 导弹飞行配置DA */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config")
	TObjectPtr<UNeonStageMissileDataAsset> MissileConfig;
#pragma endregion

#pragma region Bullet System API
public:
	/**
	 * 应用子弹到脉冲的转换
	 * @param: HitResult 子弹在领域介质面的命中点
	 * return: bool 子弹转换是否成功, 返回值为false时, 应继续保持子弹的飞行轨迹与伤害
	*/
	UFUNCTION(BlueprintImplementableEvent)
	bool ApplyBulletToPulse(const FHitResult& HitResult,int32 WeaponItemID = -1);

	/** 
	 * 获取领域区域内的最近的怪物信息
	 * @param: HitResult 子弹在领域介质面的命中点
	 * return FHomingAreaTargetData 怪物位置信息
	*/
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	FHomingAreaTargetData GetClosestMonsterData(FHitResult& HitResult,bool& IsJumpHit);

	/** 子弹穿透领域介质面, 应用贴花效果 */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void OnWeaponBulletHit(FHitResult HitResult);
#pragma endregion
	
#pragma region Replicate
public:
	UPROPERTY(Replicated, BlueprintReadWrite)
	TWeakObjectPtr<AActor> AutoHomingMissile;

	// 通过属性同步, 考虑断线重连的情形
	UPROPERTY(ReplicatedUsing=OnStateChanged)
	bool bMissileLanded = false;
	
	UPROPERTY(Replicated)
	FSkillHomingAreaHitDatArray AllHitData;
	
#pragma endregion
};