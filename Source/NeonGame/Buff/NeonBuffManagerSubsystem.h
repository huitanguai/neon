// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BuffItem/NeonBuffBase.h"
#include "Character/NeonCharacterDefines.h"
#include "Subsystems/WorldSubsystem.h"
#include "NeonBuffManagerSubsystem.generated.h"

USTRUCT()
struct FNeonBuffContainer
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<ENeonBuffType, TObjectPtr<UNeonBuffBase>> BuffMap;
};

USTRUCT()
struct FPendingBuffOperation
{
	GENERATED_BODY()

	TWeakObjectPtr<AActor> TargetActor;
	TWeakObjectPtr<AActor> InstigatorActor;
	FBuffConfig           BuffConfig;
	FBuffContext          BuffContext;
	ENeonBuffType         BuffType = ENeonBuffType::None;
	int32                 TeamID = INDEX_NONE;
	bool                  bIsAdd = false;
	

	FPendingBuffOperation() = default;

	// Remove
	FPendingBuffOperation(AActor* InActor, const FBuffContext& InContext, ENeonBuffType InBuffType)
		: TargetActor(InActor)
		, BuffContext(InContext)
		, BuffType(InBuffType)
	    , TeamID(INDEX_NONE)
		, bIsAdd(false)
	{}

	// Add (初始化顺序与成员声明顺序一致)
	FPendingBuffOperation(AActor* InTargetActor, AActor* InInstigatorActor, const FBuffConfig& InBuffConfig, const FBuffContext& InContext, int32 InTeamID = INDEX_NONE)
		: TargetActor(InTargetActor)
		, InstigatorActor(InInstigatorActor)
		, BuffConfig(InBuffConfig)
		, BuffContext(InContext)
		, BuffType(InBuffConfig.BuffType)
	    , TeamID(InTeamID)
		, bIsAdd(true)
	{}
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBuffStatusChangeDelegate, ANeonCharacterBase*,BuffReciver,FBuffStatusNotify, StatusNotify);

/**
 * 
 */
UCLASS(BlueprintType)
class NEONGAME_API UNeonBuffManagerSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return true; }
	virtual void Deinitialize() override;

	// 获取实例
	static UNeonBuffManagerSubsystem* Get(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable)
	void AddBuff(AActor* Target, const FBuffConfig& BuffConfig, FBuffContext& BuffContext,AActor* Instigator = nullptr,int32 TeamID = -1);

	UFUNCTION(BlueprintCallable)
	void RemoveBuff(AActor* Target, ENeonBuffType BuffType,FBuffContext&  BuffContext);

	UFUNCTION(BlueprintCallable)
	float GetBuffStacks(const AActor* Target, ENeonBuffType BuffType) const;

	const FNeonBuffContainer* GetBuffContainer(const AActor* Target) const;
	
	void RemoveAllBuffs(AActor* Target, FBuffContext* BuffContext);

	UPROPERTY(BlueprintAssignable, Category = "Neon|BUFF")
	FBuffStatusChangeDelegate OnAutonomousCharacterBuffStatusChange;

	UPROPERTY(BlueprintAssignable, Category = "Neon|BUFF")
	FBuffStatusChangeDelegate OnServerCharacterBuffStatusChange;
private:
	// 存储所有Actor的Buff
	UPROPERTY()
	TMap<TWeakObjectPtr<AActor>, FNeonBuffContainer> ActorBuffs;
    
	void CleanupInvalidReferences();

	UPROPERTY()
	TArray<FPendingBuffOperation> PendingBuffOperations;	// 延迟处理列表，记录请求顺序
	
	void RemoveBuffInner(AActor* Target, ENeonBuffType BuffType,FBuffContext&  BuffContext);
	void AddBuffInner(AActor* Target, const FBuffConfig& BuffConfig, FBuffContext& BuffContext,AActor* Instigator = nullptr,int32 TeamID = INDEX_NONE);

	UPROPERTY()
	float CleanupTimer = 0.f;
	
	TWeakObjectPtr<AActor> FindKeyByActor(const AActor* Target) const;
	const FNeonBuffContainer* GetContainerSafe(const AActor* Target) const;
};
