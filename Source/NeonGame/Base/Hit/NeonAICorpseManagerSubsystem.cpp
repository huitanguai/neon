// Fill out your copyright notice in the Description page of Project Settings.

#include "Base/Hit/NeonAICorpseManagerSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "AI/Character/NeonAICharacter.h"
#include "Base/Hit/NeonHitCommon.h"
#include "Base/Hit/NeonDismemberPart.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "AI/NeonAILog.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Tools/NeonLogSetting.h"

FNeonDismemberPartInfo::FNeonDismemberPartInfo()
	: SpawnTimestamp(0.0)
	, DismemberPartType(EDismemberPartType::Part)
{
}

FNeonDismemberPartInfo::FNeonDismemberPartInfo(ANeonDismemberPart* InActor, UHitReactionComponent* InComponent, const FVector& InLocation, double InTimestamp, EDismemberPartType InType)
	: DismemberPartActor(InActor)
	, AssociatedHitReactionComponent(InComponent)
	, SpawnLocation(InLocation)
	, SpawnTimestamp(InTimestamp)
	, DismemberPartType(InType)
{
}

void UNeonAICorpseManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	CorpseList.Empty();
	CorpseIndexMap.Empty();
	DismemberPartList.Empty();
	DismemberPartIndexMap.Empty();
	
	NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::Initialize - AI Corpse Manager Subsystem Initialized"));
}

void UNeonAICorpseManagerSubsystem::Deinitialize()
{
	// 清理所有尸体和残肢引用
	CorpseList.Empty();
	CorpseIndexMap.Empty();
	DismemberPartList.Empty();
	DismemberPartIndexMap.Empty();
	
	Super::Deinitialize();
}

void UNeonAICorpseManagerSubsystem::RegisterCorpse(AActor* CorpseActor, UHitReactionComponent* HitReactionComponent)
{
	// 检查是否启用尸体管理器
	if (!IsCorpseManagerEnabled())
	{
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Verbose, TEXT("UNeonAICorpseManagerSubsystem::RegisterCorpse - Corpse manager is disabled"));
		return;
	}

	if (!CorpseActor || !HitReactionComponent)
	{
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Warning, TEXT("UNeonAICorpseManagerSubsystem::RegisterCorpse - Invalid parameters"));
		return;
	}

	// 检查是否已经注册
	if (CorpseIndexMap.Contains(HitReactionComponent))
	{
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Warning, TEXT("UNeonAICorpseManagerSubsystem::RegisterCorpse - Corpse already registered: %s"), 
			*GetNameSafe(CorpseActor));
		return;
	}

	// 只处理AI角色
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(CorpseActor);
	if (!AICharacter)
	{
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Verbose, TEXT("UNeonAICorpseManagerSubsystem::RegisterCorpse - Not an AI character, skipping: %s"), 
			*GetNameSafe(CorpseActor));
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Warning, TEXT("UNeonAICorpseManagerSubsystem::RegisterCorpse - World is null"));
		return;
	}

	// 获取死亡位置和时间戳
	FVector DeathLocation = CorpseActor->GetActorLocation();
	double DeathTimestamp = World->GetTimeSeconds();

	// 创建尸体信息
	FNeonAICorpseInfo CorpseInfo(CorpseActor, HitReactionComponent, DeathLocation, DeathTimestamp);
	
	// 添加到列表
	int32 NewIndex = CorpseList.Add(CorpseInfo);
	CorpseIndexMap.Add(HitReactionComponent, NewIndex);

	NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::RegisterCorpse - Registered corpse: %s, Total: %d"), 
		*GetNameSafe(CorpseActor), CorpseList.Num());

	// 检查是否需要清理
	CheckAndCleanupCorpses();
}

void UNeonAICorpseManagerSubsystem::UnregisterCorpse(UHitReactionComponent* HitReactionComponent)
{
	if (!HitReactionComponent)
	{
		return;
	}

	// 查找索引
	int32* IndexPtr = CorpseIndexMap.Find(HitReactionComponent);
	if (!IndexPtr)
	{
		// 未找到，可能已经被清理了
		return;
	}

	int32 Index = *IndexPtr;
	if (!CorpseList.IsValidIndex(Index))
	{
		// 索引无效，清理映射表
		CorpseIndexMap.Remove(HitReactionComponent);
		return;
	}

	// 移除尸体信息
	FNeonAICorpseInfo RemovedCorpse = CorpseList[Index];
	CorpseList.RemoveAtSwap(Index);
	CorpseIndexMap.Remove(HitReactionComponent);

	// 更新映射表中的索引（因为使用了RemoveAtSwap，需要更新被交换元素的索引）
	if (CorpseList.IsValidIndex(Index))
	{
		// 被交换到当前位置的元素
		FNeonAICorpseInfo& SwappedCorpse = CorpseList[Index];
		if (SwappedCorpse.HitReactionComponent.IsValid())
		{
			CorpseIndexMap[SwappedCorpse.HitReactionComponent] = Index;
		}
	}

	NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::UnregisterCorpse - Unregistered corpse: %s, Remaining: %d"), 
		*GetNameSafe(RemovedCorpse.CorpseActor.Get()), CorpseList.Num());
}

int32 UNeonAICorpseManagerSubsystem::GetMaxCorpseCount() const
{
	const UNeonHitSettings* Settings = UNeonHitSettings::Get();
	if (Settings)
	{
		return Settings->CorpseManagerInfo.MaxCorpseCount;
	}
	return 50; // 默认值
}

bool UNeonAICorpseManagerSubsystem::IsCorpseManagerEnabled() const
{
	const UNeonHitSettings* Settings = UNeonHitSettings::Get();
	if (Settings)
	{
		return Settings->CorpseManagerInfo.bEnableCorpseManager;
	}
	return true; // 默认启用
}

void UNeonAICorpseManagerSubsystem::ClearAllCorpses()
{
	// 销毁所有尸体
	for (const FNeonAICorpseInfo& CorpseInfo : CorpseList)
	{
		DestroyCorpse(CorpseInfo);
	}

	CorpseList.Empty();
	CorpseIndexMap.Empty();
	
	NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::ClearAllCorpses - All corpses cleared"));
}

void UNeonAICorpseManagerSubsystem::RegisterDismemberPart(ANeonDismemberPart* DismemberPart, UHitReactionComponent* AssociatedHitReactionComponent)
{
	// 检查是否启用尸体管理器
	if (!IsCorpseManagerEnabled())
	{
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Verbose, TEXT("UNeonAICorpseManagerSubsystem::RegisterDismemberPart - Corpse manager is disabled"));
		return;
	}

	if (!DismemberPart)
	{
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Warning, TEXT("UNeonAICorpseManagerSubsystem::RegisterDismemberPart - Invalid DismemberPart parameter"));
		return;
	}

	// 检查是否已经注册
	if (DismemberPartIndexMap.Contains(DismemberPart))
	{
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Warning, TEXT("UNeonAICorpseManagerSubsystem::RegisterDismemberPart - DismemberPart already registered: %s"), 
			*GetNameSafe(DismemberPart));
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Warning, TEXT("UNeonAICorpseManagerSubsystem::RegisterDismemberPart - World is null"));
		return;
	}

	// 获取生成位置和时间戳
	FVector SpawnLocation = DismemberPart->GetActorLocation();
	double SpawnTimestamp = World->GetTimeSeconds();

	// 获取残肢类型（从残肢本身获取）
	EDismemberPartType PartType = DismemberPart->GetDismemberPartType();

	// 创建残肢信息
	FNeonDismemberPartInfo DismemberPartInfo(DismemberPart, AssociatedHitReactionComponent, SpawnLocation, SpawnTimestamp, PartType);
	
	// 添加到列表
	int32 NewIndex = DismemberPartList.Add(DismemberPartInfo);
	DismemberPartIndexMap.Add(DismemberPart, NewIndex);

	NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::RegisterDismemberPart - Registered dismember part: %s, Type: %d, Total: %d"), 
		*GetNameSafe(DismemberPart), (int32)PartType, DismemberPartList.Num());

	// 检查是否需要清理
	CheckAndCleanupDismemberParts();
}

void UNeonAICorpseManagerSubsystem::UnregisterDismemberPart(ANeonDismemberPart* DismemberPart)
{
	if (!DismemberPart)
	{
		return;
	}

	// 查找索引
	int32* IndexPtr = DismemberPartIndexMap.Find(DismemberPart);
	if (!IndexPtr)
	{
		// 未找到，可能已经被清理了
		return;
	}

	int32 Index = *IndexPtr;
	if (!DismemberPartList.IsValidIndex(Index))
	{
		// 索引无效，清理映射表
		DismemberPartIndexMap.Remove(DismemberPart);
		return;
	}

	// 移除残肢信息
	FNeonDismemberPartInfo RemovedPart = DismemberPartList[Index];
	DismemberPartList.RemoveAtSwap(Index);
	DismemberPartIndexMap.Remove(DismemberPart);

	// 更新映射表中的索引（因为使用了RemoveAtSwap，需要更新被交换元素的索引）
	if (DismemberPartList.IsValidIndex(Index))
	{
		// 被交换到当前位置的元素
		FNeonDismemberPartInfo& SwappedPart = DismemberPartList[Index];
		if (SwappedPart.DismemberPartActor.IsValid())
		{
			DismemberPartIndexMap[SwappedPart.DismemberPartActor] = Index;
		}
	}

	NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::UnregisterDismemberPart - Unregistered dismember part: %s, Remaining: %d"), 
		*GetNameSafe(RemovedPart.DismemberPartActor.Get()), DismemberPartList.Num());
}

void UNeonAICorpseManagerSubsystem::ClearAllDismemberParts()
{
	// 销毁所有残肢
	for (const FNeonDismemberPartInfo& DismemberPartInfo : DismemberPartList)
	{
		DestroyDismemberPart(DismemberPartInfo);
	}

	DismemberPartList.Empty();
	DismemberPartIndexMap.Empty();
	
	NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::ClearAllDismemberParts - All dismember parts cleared"));
}

UNeonAICorpseManagerSubsystem* UNeonAICorpseManagerSubsystem::Get(const UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return nullptr;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	return World->GetSubsystem<UNeonAICorpseManagerSubsystem>();
}

void UNeonAICorpseManagerSubsystem::CheckAndCleanupCorpses()
{
	// 先清理无效的尸体
	for (int32 i = CorpseList.Num() - 1; i >= 0; --i)
	{
		if (!CorpseList[i].IsValid())
		{
			FNeonAICorpseInfo RemovedCorpse = CorpseList[i];
			CorpseList.RemoveAtSwap(i);
			CorpseIndexMap.Remove(RemovedCorpse.HitReactionComponent);
			
			// 更新被交换元素的索引
			if (CorpseList.IsValidIndex(i))
			{
				FNeonAICorpseInfo& SwappedCorpse = CorpseList[i];
				if (SwappedCorpse.HitReactionComponent.IsValid())
				{
					CorpseIndexMap[SwappedCorpse.HitReactionComponent] = i;
				}
			}
		}
	}

	// 如果超过上限，清理尸体（考虑总数量：尸体+残肢）
	int32 CurrentMaxCount = GetMaxCorpseCount();
	int32 TotalCount = CorpseList.Num() + DismemberPartList.Num();
	
	// 如果总数超过上限，优先清理尸体，因为尸体通常更重要
	while (TotalCount > CurrentMaxCount && CorpseList.Num() > 0)
	{
		int32 IndexToRemove = FindCorpseToCleanup();
		if (IndexToRemove < 0 || !CorpseList.IsValidIndex(IndexToRemove))
		{
			// 如果找不到合适的尸体，强制清理第一个
			IndexToRemove = 0;
		}

		FNeonAICorpseInfo CorpseToRemove = CorpseList[IndexToRemove];
		DestroyCorpse(CorpseToRemove);
		
		CorpseList.RemoveAtSwap(IndexToRemove);
		CorpseIndexMap.Remove(CorpseToRemove.HitReactionComponent);
		
		// 更新被交换元素的索引
		if (CorpseList.IsValidIndex(IndexToRemove))
		{
			FNeonAICorpseInfo& SwappedCorpse = CorpseList[IndexToRemove];
			if (SwappedCorpse.HitReactionComponent.IsValid())
			{
				CorpseIndexMap[SwappedCorpse.HitReactionComponent] = IndexToRemove;
			}
		}

		// 更新总数量
		TotalCount = CorpseList.Num() + DismemberPartList.Num();

		NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::CheckAndCleanupCorpses - Removed corpse: %s, Remaining: %d (Corpses: %d, Parts: %d)"), 
			*GetNameSafe(CorpseToRemove.CorpseActor.Get()), TotalCount, CorpseList.Num(), DismemberPartList.Num());
	}

	// 如果清理尸体后仍然超过上限，清理残肢
	if (TotalCount > CurrentMaxCount)
	{
		CheckAndCleanupDismemberParts();
	}
}

void UNeonAICorpseManagerSubsystem::DestroyCorpse(const FNeonAICorpseInfo& CorpseInfo)
{
	if (!CorpseInfo.CorpseActor.IsValid() || !CorpseInfo.HitReactionComponent.IsValid())
	{
		return;
	}

	AActor* CorpseActor = CorpseInfo.CorpseActor.Get();
	UHitReactionComponent* HitReactionComponent = CorpseInfo.HitReactionComponent.Get();
	if (!CorpseActor || !HitReactionComponent)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 转换为AI角色
	ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(CorpseActor);
	if (!AICharacter)
	{
		// 如果不是AI角色，直接返回，不进行任何处理
		// 尸体管理器只管理AI角色的尸体，其他角色（如玩家）有各自的死亡流程
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Verbose, TEXT("UNeonAICorpseManagerSubsystem::DestroyCorpse - Skipping non-AI corpse: %s"), 
			*GetNameSafe(CorpseActor));
		return;
	}

	// 获取HitReactionData以判断死亡流程类型
	UHitReactionDataAsset* HitReactionData = HitReactionComponent->GetHitReactionData();
	bool bIsDoppelgangerMode = false;
	
	if (HitReactionData)
	{
		// 获取死亡配置信息
		const FDeathRagdollInfo& DeathRagdollInfo = HitReactionData->DeathRagdollInfo;
		bIsDoppelgangerMode = DeathRagdollInfo.bShouldSpawnDoppelganger;
		
		// 替身方案中，在客户端销毁对应的替身对象（ANeonDismemberPart）
		// 替身对象只在客户端存在，不存在于DS服务器
		if (bIsDoppelgangerMode && World->GetNetMode() != ENetMode::NM_DedicatedServer)
		{
			// 通过HitReactionComponent中保存的弱引用来找到对应的替身
			ANeonDismemberPart* DoppelgangerPart = HitReactionComponent->GetSpawnedDoppelgangerPart();
			if (DoppelgangerPart && !DoppelgangerPart->IsPendingKillPending())
			{
			// 先从管理器中注销，避免重复清理
			UnregisterDismemberPart(DoppelgangerPart);
			
			// 再直接调用DestroySelf方法，它会清理定时器并销毁对象
			if (DoppelgangerPart->IsValidLowLevel() && !DoppelgangerPart->IsPendingKillPending())
			{
				DoppelgangerPart->DestroySelf();
			}
				NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::DestroyCorpse - Destroyed doppelganger: %s for corpse: %s"), 
					*GetNameSafe(DoppelgangerPart), *GetNameSafe(CorpseActor));
			}
		}
	}

	// 清理所有与这个HitReactionComponent关联的残肢
	// 先收集所有需要销毁的残肢，避免在遍历时修改列表
	TArray<ANeonDismemberPart*> PartsToDestroy;
	for (const FNeonDismemberPartInfo& PartInfo : DismemberPartList)
	{
		if (PartInfo.AssociatedHitReactionComponent.IsValid() && 
			PartInfo.AssociatedHitReactionComponent.Get() == HitReactionComponent)
		{
			ANeonDismemberPart* AssociatedPart = PartInfo.DismemberPartActor.Get();
			if (AssociatedPart)
			{
				PartsToDestroy.Add(AssociatedPart);
			}
		}
	}

	// 销毁收集到的残肢（先注销再销毁）
	for (ANeonDismemberPart* PartToDestroy : PartsToDestroy)
	{
		if (PartToDestroy)
		{
			// 先注销（从列表中移除）
			UnregisterDismemberPart(PartToDestroy);
			// 再销毁残肢
			if (PartToDestroy->IsValidLowLevel() && !PartToDestroy->IsPendingKillPending())
			{
				PartToDestroy->DestroySelf();
				NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::DestroyCorpse - Destroyed associated dismember part: %s for corpse: %s"), 
					*GetNameSafe(PartToDestroy), *GetNameSafe(CorpseActor));
			}
		}
	}

	// 统一在服务器端调用OnDeathFinished完成清理（无论是否有HitReactionData或死亡流程类型）
	if (World->GetNetMode() != ENetMode::NM_Client)
	{
		AICharacter->OnDeathFinished(CorpseActor);
	}

	// 记录日志
	if (bIsDoppelgangerMode)
	{
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::DestroyCorpse - Finished death for doppelganger corpse: %s"), 
			*GetNameSafe(CorpseActor));
	}
	else if (HitReactionData)
	{
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::DestroyCorpse - Finished death for main body corpse: %s"), 
			*GetNameSafe(CorpseActor));
	}
	else
	{
		NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::DestroyCorpse - Finished death for corpse without HitReactionData: %s"), 
			*GetNameSafe(CorpseActor));
	}
}

FVector UNeonAICorpseManagerSubsystem::GetPlayerLocation() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return FVector::ZeroVector;
	}

	// 尝试获取第一个玩家控制器
	APlayerController* PlayerController = World->GetFirstPlayerController();
	if (PlayerController && PlayerController->GetPawn())
	{
		return PlayerController->GetPawn()->GetActorLocation();
	}

	// 如果获取不到，返回世界原点
	return FVector::ZeroVector;
}

int32 UNeonAICorpseManagerSubsystem::FindCorpseToCleanup() const
{
	if (CorpseList.Num() == 0)
	{
		return -1;
	}

	FVector PlayerLocation = GetPlayerLocation();
	
	// 如果无法获取玩家位置，按时间清理（最老的）
	if (PlayerLocation.IsNearlyZero())
	{
		int32 OldestIndex = 0;
		double OldestTimestamp = CorpseList[0].DeathTimestamp;
		
		for (int32 i = 1; i < CorpseList.Num(); ++i)
		{
			if (CorpseList[i].DeathTimestamp < OldestTimestamp)
			{
				OldestTimestamp = CorpseList[i].DeathTimestamp;
				OldestIndex = i;
			}
		}
		
		return OldestIndex;
	}

	// 优先按距离清理（离玩家最远的）
	// 如果距离相同（在阈值内），则按时间清理（最老的）
	int32 FarthestIndex = -1;
	float FarthestDistance = -1.0f;
	
	// 从设置中获取距离阈值
	const UNeonHitSettings* Settings = UNeonHitSettings::Get();
	float DistanceThreshold = Settings ? Settings->CorpseManagerInfo.DistanceThreshold : 1000.0f;

	for (int32 i = 0; i < CorpseList.Num(); ++i)
	{
		if (!CorpseList[i].CorpseActor.IsValid())
		{
			continue;
		}

		FVector CorpseLocation = CorpseList[i].CorpseActor->GetActorLocation();
		float Distance = FVector::Dist(PlayerLocation, CorpseLocation);

		// 如果还没有找到最远的，或者这个更远，直接选择
		if (FarthestIndex < 0 || Distance > FarthestDistance)
		{
			FarthestDistance = Distance;
			FarthestIndex = i;
		}
		// 如果距离在阈值内（视为相同距离），则比较时间，选择更老的
		else if (FMath::IsNearlyEqual(Distance, FarthestDistance, DistanceThreshold))
		{
			if (CorpseList[i].DeathTimestamp < CorpseList[FarthestIndex].DeathTimestamp)
			{
				FarthestDistance = Distance;
				FarthestIndex = i;
			}
		}
	}

	// 如果没找到有效的，返回第一个
	if (FarthestIndex < 0)
	{
		FarthestIndex = 0;
	}

	return FarthestIndex;
}

void UNeonAICorpseManagerSubsystem::CheckAndCleanupDismemberParts()
{
	// 先清理无效的残肢
	for (int32 i = DismemberPartList.Num() - 1; i >= 0; --i)
	{
		if (!DismemberPartList[i].IsValid())
		{
			FNeonDismemberPartInfo RemovedPart = DismemberPartList[i];
			DismemberPartList.RemoveAtSwap(i);
			DismemberPartIndexMap.Remove(RemovedPart.DismemberPartActor);
			
			// 更新被交换元素的索引
			if (DismemberPartList.IsValidIndex(i))
			{
				FNeonDismemberPartInfo& SwappedPart = DismemberPartList[i];
				if (SwappedPart.DismemberPartActor.IsValid())
				{
					DismemberPartIndexMap[SwappedPart.DismemberPartActor] = i;
				}
			}
		}
	}

	// 如果超过上限，清理残肢（使用与尸体相同的上限设置）
	int32 CurrentMaxCount = GetMaxCorpseCount();
	// 计算总数量（尸体+残肢），如果总数超过上限，则清理残肢
	int32 TotalCount = CorpseList.Num() + DismemberPartList.Num();
	
	if (TotalCount > CurrentMaxCount)
	{
		// 优先清理残肢，因为残肢通常更重要
		int32 TargetDismemberPartCount = FMath::Max(0, CurrentMaxCount - CorpseList.Num());
		
		while (DismemberPartList.Num() > TargetDismemberPartCount)
		{
			int32 IndexToRemove = FindDismemberPartToCleanup();
			if (IndexToRemove < 0 || !DismemberPartList.IsValidIndex(IndexToRemove))
			{
				// 如果找不到合适的残肢，强制清理第一个
				IndexToRemove = 0;
			}

			FNeonDismemberPartInfo PartToRemove = DismemberPartList[IndexToRemove];
			DestroyDismemberPart(PartToRemove);
			
			DismemberPartList.RemoveAtSwap(IndexToRemove);
			DismemberPartIndexMap.Remove(PartToRemove.DismemberPartActor);
			
			// 更新被交换元素的索引
			if (DismemberPartList.IsValidIndex(IndexToRemove))
			{
				FNeonDismemberPartInfo& SwappedPart = DismemberPartList[IndexToRemove];
				if (SwappedPart.DismemberPartActor.IsValid())
				{
					DismemberPartIndexMap[SwappedPart.DismemberPartActor] = IndexToRemove;
				}
			}

			NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::CheckAndCleanupDismemberParts - Removed dismember part: %s, Remaining: %d"), 
				*GetNameSafe(PartToRemove.DismemberPartActor.Get()), DismemberPartList.Num());
		}
	}
}

void UNeonAICorpseManagerSubsystem::DestroyDismemberPart(const FNeonDismemberPartInfo& DismemberPartInfo)
{
	if (!DismemberPartInfo.DismemberPartActor.IsValid())
	{
		return;
	}

	ANeonDismemberPart* DismemberPart = DismemberPartInfo.DismemberPartActor.Get();
	if (!DismemberPart)
	{
		return;
	}

	// 调用残肢的销毁方法
	DismemberPart->DestroySelf();
	
	NEON_UE_LOG(this,  LogNeonAIDismemberment, Log, TEXT("UNeonAICorpseManagerSubsystem::DestroyDismemberPart - Destroyed dismember part: %s"), 
		*GetNameSafe(DismemberPart));
}

int32 UNeonAICorpseManagerSubsystem::FindDismemberPartToCleanup() const
{
	if (DismemberPartList.Num() == 0)
	{
		return -1;
	}

	FVector PlayerLocation = GetPlayerLocation();
	
	// 如果无法获取玩家位置，按时间清理（最老的）
	if (PlayerLocation.IsNearlyZero())
	{
		int32 OldestIndex = 0;
		double OldestTimestamp = DismemberPartList[0].SpawnTimestamp;
		
		for (int32 i = 1; i < DismemberPartList.Num(); ++i)
		{
			if (DismemberPartList[i].SpawnTimestamp < OldestTimestamp)
			{
				OldestTimestamp = DismemberPartList[i].SpawnTimestamp;
				OldestIndex = i;
			}
		}
		
		return OldestIndex;
	}

	// 优先按距离清理（离玩家最远的）
	// 如果距离相同（在阈值内），则按时间清理（最老的）
	int32 FarthestIndex = -1;
	float FarthestDistance = -1.0f;
	
	// 从设置中获取距离阈值
	const UNeonHitSettings* Settings = UNeonHitSettings::Get();
	float DistanceThreshold = Settings ? Settings->CorpseManagerInfo.DistanceThreshold : 1000.0f;

	for (int32 i = 0; i < DismemberPartList.Num(); ++i)
	{
		if (!DismemberPartList[i].DismemberPartActor.IsValid())
		{
			continue;
		}

		FVector PartLocation = DismemberPartList[i].DismemberPartActor->GetActorLocation();
		float Distance = FVector::Dist(PlayerLocation, PartLocation);

		// 如果还没有找到最远的，或者这个更远，直接选择
		if (FarthestIndex < 0 || Distance > FarthestDistance)
		{
			FarthestDistance = Distance;
			FarthestIndex = i;
		}
		// 如果距离在阈值内（视为相同距离），则比较时间，选择更老的
		else if (FMath::IsNearlyEqual(Distance, FarthestDistance, DistanceThreshold))
		{
			if (DismemberPartList[i].SpawnTimestamp < DismemberPartList[FarthestIndex].SpawnTimestamp)
			{
				FarthestDistance = Distance;
				FarthestIndex = i;
			}
		}
	}

	// 如果没找到有效的，返回第一个
	if (FarthestIndex < 0)
	{
		FarthestIndex = 0;
	}

	return FarthestIndex;
}

