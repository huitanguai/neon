// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameFramework/Actor.h"
#include "NeonItemInteractBase.generated.h"

class UItemInteractDataBase;
enum class ECheckInteractResult : uint8;


UCLASS(Blueprintable,BlueprintType)
class NEONGAME_API ANeonItemInteractBase : public AActor
{
	GENERATED_BODY()
	
public:	
	ANeonItemInteractBase();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual ECheckInteractResult CheckOverlap(AActor* OtherActor);

	//可视开始回调
	virtual void OnVisibleOverlapBegin(AActor* OtherActor);
	
	//可视结束回调
	virtual void OnVisibleOverlapEnd(AActor* OtherActor);
	
	//交互开始回调
	virtual bool OnInteractOverlapBegin(AActor* OtherActor);
	
	//交互结束回调
	virtual void OnInteractOverlapEnd(AActor* OtherActor);

	UFUNCTION(BlueprintCallable)
	virtual int32 GetID() { return 0; }

	// 获取边界尺寸
	virtual float GetBorderSize();

	//获取可视范围
	virtual float GetVisibleRadius();

	//选取的角度余弦值范围
	virtual void GetAngleCosineValueRange(float Lowvalue, float Upvalue);

	//获取交互数据
	virtual UItemInteractDataBase* GetItemInteractData(int64 PlayerUID, int32 ConfigID);

	// 因为值是uint32的范围，且小于int64，所以可互相转化
	UFUNCTION(BlueprintCallable)
	int64 GetInstanceIndex();

protected:
	//实列唯一标识
	UPROPERTY(ReplicatedUsing = OnRep_ItemInstanceIndex)
	uint32  ItemInstanceIndex{ 0 };

	UFUNCTION()
	void OnRep_ItemInstanceIndex();

private:
};
