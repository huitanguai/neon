// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#if WITH_GAMEPLAY_DEBUGGER_MENU
#include "GameplayDebuggerCategory.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "AI/Hatred/NeonAIHatredBucket.h"

class AActor;
class AAIController;
class APawn;
class APlayerController;
class UNeonAIHatredComponent;

class FGameplayDebuggerCategory_NeonAIHatred : public FGameplayDebuggerCategory
{
public:
	FGameplayDebuggerCategory_NeonAIHatred();

	virtual void CollectData(APlayerController* OwnerPC, AActor* DebugActor) override;
	virtual void DrawData(APlayerController* OwnerPC, FGameplayDebuggerCanvasContext& CanvasContext) override;

	static TSharedRef<FGameplayDebuggerCategory> MakeInstance();

protected:
	struct FRepData
	{
		// 基本组件信息
		FString OwnerName;
		FString PawnName;
		bool bIsHatredComponentValid;
		bool bIsHatredBucketValid;
		
		// 仇恨配置信息
		FString HatredConfigName;
		
		// 收集所有桶数据
		TArray<FString> BucketNames;
		TArray<FString> BucketDescriptions;

		// 主要目标信息
		FString MainTargetName;
		FString MainTargetType;
		FString MainTargetDetectionMode;
		FVector MainTargetLocation;
		float MainTargetScore;
		
		// 传统仇恨系统数据
		// int32 PotentialTargetsCount;
		// int32 CachedSightActorsCount;
		// int32 CachedDamageActorsCount;
		// int32 BroadcastActorsCount;
		// float TargetSelectDistanceLimit;
		// float MaxTrackTimeOfTarget;

		FNetworkGUID TargetNetworkGUID;

		// 序列化函数用于网络同步
		void Serialize(FArchive& Ar);
	};
	
	FRepData DataPack;
};

#endif // WITH_GAMEPLAY_DEBUGGER_MENU 