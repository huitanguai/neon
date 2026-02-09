#include "NeonAIDeliverySpawner_InvasionEvent.h"

#include "NeonAIDeliveryTransformGenerator_ClusterNavigablePoint.h"
#include "NeonAIDeliveryTransformGenerator_RandomNavigablePoint.h"
#include "AI/NeonAIConfigAsset.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "Base/Components/NeonGameplayEventComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "NeonAIDeliverySubsystem.h"
#include "AI/Invasion/NeonAIInvasionSubsystem.h"
#include "AI/Invasion/NeonGameplayEvent_AIInvasion.h"
#include "Tools/NeonLogSetting.h"

namespace UE::NeonAI::Delivery
{
	static int32 MaxFailedTryGenerateLocationCountCVar = 10;
	static FAutoConsoleVariableRef CVarMaxFailedTryGenerateLocationCount(
		TEXT("NeonAI.Delivery.MaxFailedTryGenerateLocationCount"),
		MaxFailedTryGenerateLocationCountCVar,
		TEXT("最大尝试生成位置失败次数"),
		ECVF_Default);

	static int32 CVarMaxSpawnAINumPerFrame = 5;
	static FAutoConsoleVariableRef CVarMaxSpawnAINumPerFrameRef(
		TEXT("NeonAI.Delivery.MaxSpawnAINumPerFrame"),
		CVarMaxSpawnAINumPerFrame,
		TEXT("每帧最大生成AI数量"),
		ECVF_Default);
}

UNeonAIDeliverySpawner_InvasionEvent::UNeonAIDeliverySpawner_InvasionEvent()
	: Super(FObjectInitializer::Get())
{
	CachedInvasionEventData = FNeonAIInvasionEventData();
}

void UNeonAIDeliverySpawner_InvasionEvent::Initialize(UNeonAISpawnerSubsystemBase* DeliverySubsystem)
{
	Super::Initialize(DeliverySubsystem);
	if (IsValid(DeliverySubsystem))
	{
		if (UWorld* World = DeliverySubsystem->GetWorld())
		{
			if (UGameplayMessageSubsystem::HasInstance(World))
			{
				if (UGameplayMessageSubsystem* MessageSubsystem = &UGameplayMessageSubsystem::Get(World))
				{
					InvasionEventListenerHandle = MessageSubsystem->RegisterListener(InvasionEventTag, this, &ThisClass::OnInvasionEventHappened);
				}
			}
			CachedInvasionSubsystem = World->GetSubsystem<UNeonAIInvasionSubsystem>();
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAIDelivery, Error, TEXT("UNeonAIDeliverySpawner_InvasionEvent: DeliverySubsystem is invalid"))
	}
}

void UNeonAIDeliverySpawner_InvasionEvent::Reset()
{
	Super::Reset();
	if (IsValid(CachedDeliverySubsystem))
	{
		if (UWorld* World = CachedDeliverySubsystem->GetWorld())
		{
			if (UGameplayMessageSubsystem::HasInstance(World))
			{
				if (UGameplayMessageSubsystem* MessageSubsystem = &UGameplayMessageSubsystem::Get(World))
				{
					MessageSubsystem->UnregisterListener(InvasionEventListenerHandle);
				}
			}
		}
	}
	else
	{
		NEON_UE_LOG(this, LogNeonAIDelivery, Error, TEXT("UNeonAIDeliverySpawner_InvasionEvent: DeliverySubsystem is invalid"))
	}
	CachedDeliverySubsystem = nullptr;
	ResetRuntimeData();
}

bool UNeonAIDeliverySpawner_InvasionEvent::GenerateLocation_Sync_Implementation(const float DeltaTime)
{
	if (!IsLocationGenerateFinished())
	{
		if (IsCurrentClusterLocationGenerateFinished())
		{
			GoToNextCluster();
		}
		
		if (IsCurrentClusterGroupLocationGenerateFinished())
		{
			if (!GoToNextClusterGroup())
			{
				return false;
			}
		}

		if (ClusterSpawnParam.IsClusterValid())
		{
			const int32 OldLocationGeneratedNum = SpawnParams.Num();
			const FNeonAITransformGeneratorParam TransformParam = GetTransformGeneratorParam(CachedDeliverySubsystem);
			if (!TransformParam.AgentParams.IsEmpty())
			{
				GenerateTransformInRange<FNeonAIDeliveryClusterNavigablePointTransformPayLoad, FNeonAIDeliverySpawnParam>(CachedDeliverySubsystem, TransformParam, SpawnParams);
			}
			const int32 NewLocationGeneratedNum = SpawnParams.Num();
			ClusterSpawnParam.LocationGeneratedNum += NewLocationGeneratedNum - OldLocationGeneratedNum;

			// 为新增的生成位置设置生成时间
			if (NewLocationGeneratedNum > OldLocationGeneratedNum)
			{
				// 获取当前Cluster的Index和CenterPoint
				int32 CurrentClusterIndex = INDEX_NONE;
				FVector CurrentClusterCenterPoint = FAISystem::InvalidLocation;
				if (UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint* ClusterNavigablePointGenerator = Cast<UNeonAIDeliveryTransformGenerator_ClusterNavigablePoint>(TransformGenerator))
				{
					const TArray<FVector>& CenterPoints = ClusterNavigablePointGenerator->GetCenterPoints();
					CurrentClusterIndex = CenterPoints.Num() - 1;
					CurrentClusterCenterPoint = CenterPoints[CurrentClusterIndex];
				}
				
				const float CurrentTime = CachedDeliverySubsystem->GetWorld()->GetTimeSeconds();
				float NextSpawnTime = CurrentTime;
				
				// 为每个怪物设置随机生成时间
				for (int32 i = OldLocationGeneratedNum; i < NewLocationGeneratedNum; ++i)
				{
					// 当前Cluster集群中的第一个怪物，添加初始延迟
					if (i == OldLocationGeneratedNum)
					{
						if (ClusterGroupSpawnParam.ClusterGroupSpawnConfig)
						{
							NextSpawnTime += ClusterGroupSpawnParam.ClusterGroupSpawnConfig->InitialSpawnDelay;
						}
					}
					// 当前Cluster集群中的其他怪物，根据配置的随机生成间隔
					else
					{
						if (ClusterGroupSpawnParam.ClusterGroupSpawnConfig)
						{
							NextSpawnTime += ClusterGroupSpawnParam.ClusterGroupSpawnConfig->GetRandomSpawnInterval();
						}
						else
						{
							NextSpawnTime += 0.3f; // 默认间隔
						}
					}
					FMonsterSpawnTimeInfo SpawnTimeInfo;
					SpawnTimeInfo.SpawnParamIndex = i;
					SpawnTimeInfo.ClusterIndex = CurrentClusterIndex;
					
					SpawnTimeInfo.SpawnTime = NextSpawnTime;
					PendingSpawnTimeInfos.Add(SpawnTimeInfo);
				}
				
				if (IsValid(CachedInvasionEvent))
				{
					CachedInvasionEvent->AddClusterEntry(CurrentClusterIndex, CurrentClusterCenterPoint, NewLocationGeneratedNum - OldLocationGeneratedNum);
				}
				FailedTryGenerateLocationCount = 0;
			}
			else
			{
				FailedTryGenerateLocationCount++;
				if (FailedTryGenerateLocationCount >= UE::NeonAI::Delivery::MaxFailedTryGenerateLocationCountCVar)
				{
					NEON_UE_LOG(this, LogNeonAIDelivery, Error, TEXT("UNeonAIDeliverySpawner_InvasionEvent: Failed to generate location for cluster %d. Totally generated location num: %d"), ClusterSpawnParam.ClusterIndex, OldLocationGeneratedNum);
					NotifyInvasionEventEnd();
				}
			}
			return true;
		}
	}
	return false;
}

void UNeonAIDeliverySpawner_InvasionEvent::ProcessSpawning_Implementation(const float DeltaTime)
{
	if (IsClusterGroupSpawnFinished())
	{
		NotifyInvasionEventEnd();
		return;
	}

	int32 CurrentSpawnAINum = 0;
	// 检查并生成下一个怪物
	while (CurrentSpawnAINum < UE::NeonAI::Delivery::CVarMaxSpawnAINumPerFrame && CanSpawnNextMonster(CachedDeliverySubsystem))
	{
		// 判断单个Cluster是否生成完毕
		const int32 NextSpawnClusterIndex = !PendingSpawnTimeInfos.IsEmpty() ? PendingSpawnTimeInfos[0].ClusterIndex : INDEX_NONE;
		if (LastSpawnClusterIndex == INDEX_NONE || (NextSpawnClusterIndex != INDEX_NONE && LastSpawnClusterIndex != NextSpawnClusterIndex))
		{
			if (IsValid(CachedInvasionEvent) && LastSpawnClusterIndex != INDEX_NONE)
			{
				CachedInvasionEvent->RemoveClusterEntry(LastSpawnClusterIndex);
			}
			LastSpawnClusterIndex = NextSpawnClusterIndex;
		}
		
		const int32 NextIndex = GetNextMonsterIndexToSpawn(CachedDeliverySubsystem);
		if (NextIndex >= 0 && NextIndex < SpawnParams.Num())
		{
			FNeonAIDeliverySpawnAdditionalParams OverrideSpawnParam;
			OverrideSpawnParam.BehaviorState = OverrideBehaviorState;

			auto& SpawnParam = SpawnParams[NextIndex];
			
			FNeonAIDeliverySpawnResult DeliverySpawnResult = CachedDeliverySubsystem->SpawnAI(SpawnParam, OverrideSpawnParam);
			if (DeliverySpawnResult.SpawnedObject.IsValid())
			{
				SpawnResults.Add(DeliverySpawnResult);
				CurrentSpawnAINum++;
			}
		}
	}
}

bool UNeonAIDeliverySpawner_InvasionEvent::IsActive_Implementation() const
{
	if (!Super::IsActive_Implementation())
	{
		return false;
	}
	if (CachedDeliverySubsystem)
	{
		if (CachedInvasionEventData.StartTime >= 0.f && CachedInvasionEventData.ValidPeriod > 0.f)
		{
			double CurrentTime = CachedDeliverySubsystem->GetWorld()->GetTimeSeconds();
			return CurrentTime >= CachedInvasionEventData.StartTime && CurrentTime <= CachedInvasionEventData.StartTime + CachedInvasionEventData.ValidPeriod;
		}
	}
	return false;
}

void UNeonAIDeliverySpawner_InvasionEvent::ResetRuntimeData()
{
	CachedInvasionEventData = FNeonAIInvasionEventData();
	SpawnParams.Reset();
	SpawnResults.Reset();
	PendingSpawnTimeInfos.Reset();
	TransformGenerator->Reset();

	ClusterSpawnParam.Reset();
	ClusterGroupSpawnParam.Reset();
	CachedInvasionEvent = nullptr;
	
	LastSpawnClusterIndex = INDEX_NONE;

	FailedTryGenerateLocationCount = 0;
}

void UNeonAIDeliverySpawner_InvasionEvent::OnInvasionEventHappened(FGameplayTag EventTag,
                                                                   const FNeonAIInvasionEventData& EventData)
{
	ResetRuntimeData();
	CachedInvasionEventData = EventData;
	StartClusterGroup();

	if (CachedInvasionSubsystem)
	{
		CachedInvasionSubsystem->OnInvasionEventBegin(CachedInvasionEventData);
	}

	if (auto* GameplayEventComponent = UNeonGameplayEventComponent::GetNeonGameplayEventComponent(CachedDeliverySubsystem))
	{
		UNeonGameplayEvent_AIInvasion* InvasionEvent = NewObject<UNeonGameplayEvent_AIInvasion>(GameplayEventComponent, IsValid(InvasionEventClass) ? InvasionEventClass.Get() : UNeonGameplayEvent_AIInvasion::StaticClass(), NAME_None,  RF_Transient);
		if (GameplayEventComponent->AddGameplayEvent(InvasionEvent))
		{
			InvasionEvent->EventTag = EventTag;
			InvasionEvent->TriggerActor = CachedInvasionEventData.Trigger;
			InvasionEvent->InstigatorActor = CachedInvasionEventData.Instigator;
			InvasionEvent->TriggerLocation = CachedInvasionEventData.TriggerTransform.GetLocation();
			InvasionEvent->InstigatorLocation = CachedInvasionEventData.InstigatorTransform.GetLocation();
			InvasionEvent->MarkDirty();
			CachedInvasionEvent = InvasionEvent;
		}
	}
}

FNeonAITransformGeneratorParam UNeonAIDeliverySpawner_InvasionEvent::GetTransformGeneratorParam(const UNeonAIDeliverySubsystem* DeliverySubsystem) const
{
	FNeonAITransformGeneratorParam TransformGeneratorParam;
	if (DeliverySubsystem && ClusterSpawnParam.IsClusterValid())
	{
		for (const auto& MonsterInfo : ClusterSpawnParam.ClusterGroupSpawnInfo->MonsterInfos)
		{
			FNeonAITransformGeneratorParam_AgentParam& AgentParam = TransformGeneratorParam.AgentParams.AddDefaulted_GetRef();
			AgentParam.Type = MonsterInfo.Type;
			AgentParam.RequestNum = MonsterInfo.GetSpawnCount(CachedInvasionEventData.Magnitude);
			if (UNeonAISpawnSubsystem* SpawnSubsystem = DeliverySubsystem->GetWorld()->GetSubsystem<UNeonAISpawnSubsystem>())
			{
				AgentParam.AgentProperties = SpawnSubsystem->GetNavAgentPropertiesRefBySpawnTag(AgentParam.Type);
			}
		}
		TransformGeneratorParam.Center = CachedInvasionEventData.TriggerTransform.GetLocation();
		TransformGeneratorParam.MinRadius = MinRadius;
		TransformGeneratorParam.MaxRadius = MaxRadius;
		TransformGeneratorParam.InstigatorLocation = CachedInvasionEventData.InstigatorTransform.GetLocation();

	}
	else
	{
		NEON_UE_LOG(this, LogNeonAIDelivery, Error, TEXT("UNeonAIDeliverySpawner_InvasionEvent: ClusterSpawnParam is invalid"))
	}
	return TransformGeneratorParam;
}

bool UNeonAIDeliverySpawner_InvasionEvent::StartClusterGroup()
{
	if (IsValid(CachedDeliverySubsystem))
	{
		if (CachedInvasionEventData.EventTag.IsValid() && CachedInvasionEventData.TriggerTransform.IsValid())
		{
			// ClusterGroup没有开始
			if (!ClusterGroupSpawnParam.IsClusterGroupValid())
			{
				GameDifficultyLevel = UNeonBlueprintFunctionLibrary::GetGameDifficultyLevel(CachedDeliverySubsystem->GetWorld());
				return GoToNextClusterGroup();
			}
		}
	}
	return false;
}

bool UNeonAIDeliverySpawner_InvasionEvent::IsLocationGenerateFinished() const
{
	return ClusterGroupSpawnParam.ClusterGroupIndex == MonsterClusterGroupSpawnConfigs.Num();
}

bool UNeonAIDeliverySpawner_InvasionEvent::IsCurrentClusterGroupLocationGenerateFinished() const
{
	return ClusterGroupSpawnParam.IsClusterGroupValid() && ClusterSpawnParam.ClusterIndex == ClusterGroupSpawnParam.RequestClusterNum;
}

bool UNeonAIDeliverySpawner_InvasionEvent::IsCurrentClusterLocationGenerateFinished() const
{
	// TODO 支持单个Cluster分帧生成
	return ClusterSpawnParam.IsClusterValid() && ClusterSpawnParam.IsClusterFinished();
}

bool UNeonAIDeliverySpawner_InvasionEvent::IsClusterGroupSpawnFinished() const
{
	return IsLocationGenerateFinished() && SpawnParams.Num() == SpawnResults.Num();
}

bool UNeonAIDeliverySpawner_InvasionEvent::GoToNextClusterGroup()
{
	if (IsValid(CachedDeliverySubsystem))
	{
		const float CurrentTime = CachedDeliverySubsystem->GetWorld()->GetTimeSeconds();
		const int32 ClusterGroupNum = MonsterClusterGroupSpawnConfigs.Num();
		int32 NextClusterGroupIndex = INDEX_NONE;
		if (ClusterGroupSpawnParam.IsClusterGroupValid())
		{
			const float Interval = MonsterClusterGroupSpawnConfigs[ClusterGroupSpawnParam.ClusterGroupIndex].NextInterval;
			if (CurrentTime > Interval + ClusterGroupSpawnParam.ClusterGroupStartTime)
			{
				NextClusterGroupIndex = ClusterGroupSpawnParam.ClusterGroupIndex + 1;
			}
			else
			{
				// Wait For Interval
				return false;
			}
		}
		else
		// 初始化
		{
			NextClusterGroupIndex = 0;
		}
		ClusterGroupSpawnParam.Reset();
		ClusterGroupSpawnParam.ClusterGroupIndex = NextClusterGroupIndex;
		ClusterGroupSpawnParam.bInitialized = true;
		if (NextClusterGroupIndex >= 0 && NextClusterGroupIndex < ClusterGroupNum)
		{
			ClusterGroupSpawnParam.ClusterGroupStartTime = CurrentTime;
			ClusterGroupSpawnParam.ClusterGroupSpawnConfig = &MonsterClusterGroupSpawnConfigs[NextClusterGroupIndex];
			ClusterGroupSpawnParam.RequestClusterNum = ClusterGroupSpawnParam.ClusterGroupSpawnConfig->GetClusterCount(CachedInvasionEventData.Magnitude);
			return GoToNextCluster();
		}
	}
	return false;
}

bool UNeonAIDeliverySpawner_InvasionEvent::GoToNextCluster()
{
	const int32 ClusterNum = ClusterGroupSpawnParam.ClusterGroupSpawnConfig ? ClusterGroupSpawnParam.RequestClusterNum : 0;
	const int32 MonsterGroupNum = MonsterSpawnConfigs.Contains(GameDifficultyLevel) ? MonsterSpawnConfigs[GameDifficultyLevel].MonsterGroupInfos.Num() : 0;
	if (IsValid(CachedDeliverySubsystem) && ClusterGroupSpawnParam.IsClusterGroupValid())
	{
		int32 NextClusterIndex = -1;
		if (ClusterSpawnParam.IsClusterValid())
		{
			NextClusterIndex = ClusterSpawnParam.ClusterIndex + 1;
		}
		else
		{
			NextClusterIndex = 0;
		}

		ClusterSpawnParam.Reset();
		ClusterSpawnParam.ClusterIndex = NextClusterIndex;
		ClusterSpawnParam.ClusterStartTime = CachedDeliverySubsystem->GetWorld()->GetTimeSeconds();
		ClusterSpawnParam.bInitialized = true;
		if (NextClusterIndex >= 0 && NextClusterIndex < ClusterNum)
		{
			return RandomChooseMonsterGroupForCluster();
		}
	}
	return false;
}

bool UNeonAIDeliverySpawner_InvasionEvent::RandomChooseMonsterGroupForCluster()
{
	if (CachedDeliverySubsystem && MonsterSpawnConfigs.Num() > 0 && ClusterSpawnParam.IsClusterIndexValid(ClusterGroupSpawnParam.RequestClusterNum))
	{
		if (!MonsterSpawnConfigs.Contains(GameDifficultyLevel))
		{
			NEON_UE_LOG(this, LogNeonAIDelivery, Error, TEXT("NeonAIDeliverySpawner_InvasionEvent: MonsterSpawnConfigs does not contain difficulty level %d"), GameDifficultyLevel)
			GameDifficultyLevel = MonsterSpawnConfigs.begin()->Key;// Upgrade UE5.7
		}

		const auto& MonsterSpawnConfig = MonsterSpawnConfigs[GameDifficultyLevel];
		if (MonsterSpawnConfig.MonsterGroupInfos.IsEmpty())
		{
			NEON_UE_LOG(this, LogNeonAIDelivery, Error, TEXT("NeonAIDeliverySpawner_InvasionEvent: MonsterSpawnConfigs is empty"));
		}
		
		int TotalWeight = 0;
		for (const auto& MonsterGroupInfo : MonsterSpawnConfig.MonsterGroupInfos)
		{
			TotalWeight += MonsterGroupInfo.Weight;
		}
		if (TotalWeight > 0)
		{
			int RandomValue = FMath::RandRange(0, TotalWeight);
			for (int i = 0; i < MonsterSpawnConfig.MonsterGroupInfos.Num(); ++i)
			{
				const auto& MonsterGroupInfo = MonsterSpawnConfig.MonsterGroupInfos[i];
				RandomValue -= MonsterGroupInfo.Weight;
				if (RandomValue <= 0)
				{
					ClusterSpawnParam.ChosenMonsterGroupIndex = i;
					break;
				}
			}

			if (ClusterSpawnParam.ChosenMonsterGroupIndex == INDEX_NONE)
			{
				check(0);
			}
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAIDelivery, Error, TEXT("NeonAIDeliverySpawner_InvasionEvent: TotalWeight is 0"));
		}
		if (ClusterSpawnParam.ChosenMonsterGroupIndex != INDEX_NONE)
		{
			ClusterSpawnParam.ClusterGroupSpawnInfo = &MonsterSpawnConfig.MonsterGroupInfos[ClusterSpawnParam.ChosenMonsterGroupIndex];
			return true;
		}
	}
	return false;
}

void UNeonAIDeliverySpawner_InvasionEvent::NotifyInvasionEventEnd()
{
	if (IsValid(CachedInvasionSubsystem))
	{
		CachedInvasionSubsystem->OnInvasionEventEnd(CachedInvasionEventData);
	}
	CachedInvasionEventData.ValidPeriod = 0.f;
	if (IsValid(CachedInvasionEvent))
	{
		if (auto* GameplayEventComponent = UNeonGameplayEventComponent::GetNeonGameplayEventComponent(CachedDeliverySubsystem))
		{
			GameplayEventComponent->DestroyGameplayEvent(CachedInvasionEvent);
		}
		CachedInvasionEvent = nullptr;
	}
}

bool UNeonAIDeliverySpawner_InvasionEvent::CanSpawnNextMonster(const UNeonAIDeliverySubsystem* DeliverySubsystem) const
{
	if (!DeliverySubsystem || PendingSpawnTimeInfos.IsEmpty())
	{
		return false;
	}

	const float CurrentTime = DeliverySubsystem->GetWorld()->GetTimeSeconds();
	return PendingSpawnTimeInfos[0].SpawnTime <= CurrentTime;
}

int32 UNeonAIDeliverySpawner_InvasionEvent::GetNextMonsterIndexToSpawn(const UNeonAIDeliverySubsystem* DeliverySubsystem) const
{
	if (!DeliverySubsystem || PendingSpawnTimeInfos.IsEmpty())
	{
		return INDEX_NONE;
	}

	const int32 NextIndex = PendingSpawnTimeInfos[0].SpawnParamIndex;
	PendingSpawnTimeInfos.RemoveAt(0);
	return NextIndex;
}
