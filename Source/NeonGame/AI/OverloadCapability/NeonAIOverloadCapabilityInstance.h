// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/Object.h"
#include "NeonAIOverloadCapabilityInstance.generated.h"

struct FActorPerceptionUpdateInfo;
class UNeonAIOverloadCapabilityDataAsset;

USTRUCT(BlueprintType)
struct FNeonAIOverloadCapabilitySharedData
{
	GENERATED_BODY()
	
	/** 共享数据 */
	UPROPERTY()
	FInstancedStruct SharedData;
	
	/** 包含数据的Actors */
	UPROPERTY()
	TSet<TWeakObjectPtr<AActor>> ContainsDataActors;
};

/**
 * 重载能力实例
 */
UCLASS(DefaultToInstanced, Blueprintable, EditInlineNew, Abstract)
class NEONGAME_API UNeonAIOverloadCapabilityInstance : public UObject
{
	GENERATED_BODY()
	
public:
	UNeonAIOverloadCapabilityInstance();

	/**
	 * 启用重载能力
	 * @param InProcessAI 处理重载能力的AI
	 */
	UFUNCTION(BlueprintCallable)
	virtual void EnableOverloadCapability(AActor* InProcessAI) const;
	
	protected:
	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnEnableOverloadCapability(AActor* InProcessAI) const;
	public:
	
	/**
	 * 禁用重载能力
	 * @param InProcessAI 处理重载能力的AI
	 */
	UFUNCTION(BlueprintCallable)
	virtual void DisableOverloadCapability(AActor* InProcessAI) const;
	
	protected:
	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnDisableOverloadCapability(AActor* InProcessAI) const;
	public:
	
	/**
	 * 同步仇恨
	 * @param InProcessAI 处理的AI
	 */
	UFUNCTION(BlueprintCallable)
	virtual void SyncHatred(AActor* InProcessAI, const FActorPerceptionUpdateInfo& UpdateInfo) const;
	
	protected:
	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnSyncHatred(AActor* InProcessAI, const FActorPerceptionUpdateInfo& UpdateInfo) const;
	public:
	
	/**
	 * 同步感知
	 * @param InProcessAI 处理的AI
	 */
	UFUNCTION(BlueprintCallable)
	virtual void SyncPerception(AActor* InProcessAI, const FActorPerceptionUpdateInfo& UpdateInfo) const;
	
	protected:
	UFUNCTION(BlueprintImplementableEvent)
	void K2_OnSyncPerception(AActor* InProcessAI, const FActorPerceptionUpdateInfo& UpdateInfo) const;
	
protected:
	/**
	 * 获取共享数据结结构体类型
	 * @return 共享数据结构体类型
	 */
	UFUNCTION(BlueprintNativeEvent)
	FInstancedStruct GetSharedDataStructType() const;
	
protected:
	/**
	 * 加入共享数据队列中
	 * @param InProcessAI 处理对象
	 * @param DataID 共享数据ID
	 */	
	UFUNCTION(BlueprintCallable)
	void JoinSharedData(AActor* InProcessAI, const FName& DataID) const;

	/**
	 * 退出共享数据队列中
	 * @param InProcessAI 处理对象
	 * @param DataID 共享数据ID
	 */
	UFUNCTION(BlueprintCallable)
	void ExitSharedData(AActor* InProcessAI, const FName& DataID) const;

	/**
	 * 设置共享数据
	 * @param InProcessAI 处理对象 
	 * @param DataID 共享数据ID
	 * @param SharedData 共享数据
	 */
	UFUNCTION(BlueprintCallable)
	void SetSharedData(AActor* InProcessAI, const FName& DataID, FInstancedStruct SharedData) const;

	/**
	 * 获取共享数据
	 * @param InProcessAI 处理对象 
	 * @param DataID 共享数据ID
	 * @return 共享数据
	 */
	UFUNCTION(BlueprintCallable)
	FInstancedStruct GetSharedData(AActor* InProcessAI, const FName& DataID) const;
	
private:
	/** 重载能力的共享数据Map */
	static TMap<FName, FNeonAIOverloadCapabilitySharedData> OverloadCapabilitySharedDataMap;
	
private:
	uint8 bHasK2_OnProcessOverloadCapability : 1;
	uint8 bHasK2_OnDisableOverloadCapability : 1;
	uint8 bHasK2_OnSyncHatred : 1;
	uint8 bHasK2_OnSyncPerception : 1;
};

