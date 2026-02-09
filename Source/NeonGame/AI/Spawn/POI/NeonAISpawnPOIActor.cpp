// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAISpawnPOIActor.h"

#include "AI/NeonAILog.h"
#include "AI/NeonAICommon.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "AI/Spawn/NeonAISpawnArea.h"
#include "AI/Spawn/NeonAISpawnPoint.h"
#include "AI/Spawn/NeonAISpawnTroop.h"
#include "AI/Spawn/NeonAISpawnFeedComponent.h"
#include "NeonAIPOIActorComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "AIController.h"
#include "Character/LyraHealthComponent.h"
#include "Tools/NeonLogSetting.h"


#if WITH_EDITOR

#include "DrawDebugHelpers.h"
#include "Editor.h"
#include "Subsystems/EditorActorSubsystem.h"

#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"

#endif //WITH_EDITOR
#include <Tools/NeonGameplayGlobalGameSetting.h>

#include "AI/Behavior/NeonAIBehaviorSettings.h"
#include "AI/Component/NeonAIHatredComponent.h"

#define LOCTEXT_NAMESPACE "ANeonAISpawnPOIActor"

template<typename T>
static void CheckAndMoveToGenerationType(TArray<T>& Scr, TSet<T>& Dst)
{
	if (!Scr.IsEmpty())
	{
		Dst.Reserve(Dst.Num() + Scr.Num());
		for (const T& Element : Scr)
		{
			if (Element)
			{
				Dst.Add(Element);
			}
		}
	}
}

template<typename T>
static void CheckAndMoveToGenerationType(TSet<T>& Scr, TArray<T>& Dst)
{
	if (!Scr.IsEmpty())
	{
		Dst.Reserve(Dst.Num() + Scr.Num());
		for (const T& Element : Scr)
		{
			if (Element)
			{
				Dst.Add(Element);
			}
		}
	}
}

template <typename T>
void ShuffleArray(TArray<T>& OutArray)
{
	if (OutArray.Num() > 1)
	{
		for (int32 i = 0; i < OutArray.Num(); i++)
		{
			const int32 j = FMath::RandRange(i, OutArray.Num() - 1);
			if (i != j)
			{
				OutArray.Swap(i, j);
			}
		}
	}
}

template<typename T>
void UNeonAISpawnEntryState::CommonSpawnFeedDoUpdateFeedingCapacity(TArray<TObjectPtr<T>> Spawnables)
{
	static_assert(TIsDerivedFrom<T, INeonAISpawnFeedInterface>::IsDerived, "T must be extends INeonAISpawnFeedInterface!");
	for (auto It = Spawnables.CreateConstIterator() ; It; ++It)
	{
		auto LocalSpawnableValue = *It;
		if (LocalSpawnableValue && INeonAISpawnableInterface::Execute_IsActive(LocalSpawnableValue))
		{
			INeonAISpawnFeedInterface* LocalSpawnFeed = LocalSpawnableValue;
			if (LocalSpawnFeed)
			{
				UNeonAISpawnFeedComponent* LocalFeedComponent = LocalSpawnFeed->GetNeonAISpawnFeedComponent();
				if (LocalFeedComponent)
				{
					LocalFeedComponent->DoUpdateFeedingCapacity();
				}
			}
		}
	}
}

inline void UNeonAISpawnEntryState::SpawnFeedDoAllUpdateFeedingCapacity()
{
	do
	{
		bool bHasNotUsingPoint = false;
		for (const FEnemySpawnData& LocalSpawnData : this->SpawnEntry.EnemySpawnDatas)
		{
			if (!LocalSpawnData.CurrentSpawnPoints.IsEmpty())
			{
				CommonSpawnFeedDoUpdateFeedingCapacity(LocalSpawnData.CurrentSpawnPoints);
			}
			else
			{
				bHasNotUsingPoint = true;
			}
		}
		if (bHasNotUsingPoint)
		{
			if (!this->CurrentSpawnPoints.IsEmpty())
			{
				bHasNotUsingPoint = false;
				CommonSpawnFeedDoUpdateFeedingCapacity(this->CurrentSpawnPoints);
			}
		}
		if (bHasNotUsingPoint)
		{
			ANeonAISpawnPOIActor* LocalPOIActor = Cast<ANeonAISpawnPOIActor>(this->GetOuter());
			if (LocalPOIActor)
			{
				if(!LocalPOIActor->CurrentSpawnPoints.IsEmpty())
				{
					CommonSpawnFeedDoUpdateFeedingCapacity(LocalPOIActor->CurrentSpawnPoints);
				}
			}
		}

		bHasNotUsingPoint = false;
		for (const FEnemySpawnData& LocalSpawnData : this->SpawnEntry.EnemySpawnDatas)
		{
			if (!LocalSpawnData.CurrentSpawnAreaes.IsEmpty())
			{
				CommonSpawnFeedDoUpdateFeedingCapacity(LocalSpawnData.CurrentSpawnAreaes);
			}
			else
			{
				bHasNotUsingPoint = true;
			}
		}
		if (bHasNotUsingPoint)
		{
			if (!this->CurrentSpawnAreaes.IsEmpty())
			{
				bHasNotUsingPoint = false;
				CommonSpawnFeedDoUpdateFeedingCapacity(this->CurrentSpawnAreaes);
			}
		}
		if (bHasNotUsingPoint)
		{
			ANeonAISpawnPOIActor* LocalPOIActor = Cast<ANeonAISpawnPOIActor>(this->GetOuter());
			if (LocalPOIActor)
			{
				if (!LocalPOIActor->CurrentSpawnAreaes.IsEmpty())
				{
					CommonSpawnFeedDoUpdateFeedingCapacity(LocalPOIActor->CurrentSpawnAreaes);
				}
			}
		}

		bHasNotUsingPoint = false;
		for (const FEnemySpawnData& LocalSpawnData : this->SpawnEntry.EnemySpawnDatas)
		{
			if (!LocalSpawnData.CurrentSpawnTroops.IsEmpty())
			{
				CommonSpawnFeedDoUpdateFeedingCapacity(LocalSpawnData.CurrentSpawnTroops);
			}
			else
			{
				bHasNotUsingPoint = true;
			}
		}
		if (bHasNotUsingPoint)
		{
			if (!this->CurrentSpawnTroops.IsEmpty())
			{
				bHasNotUsingPoint = false;
				CommonSpawnFeedDoUpdateFeedingCapacity(this->CurrentSpawnTroops);
			}
		}
		if (bHasNotUsingPoint)
		{
			ANeonAISpawnPOIActor* LocalPOIActor = Cast<ANeonAISpawnPOIActor>(this->GetOuter());
			if (LocalPOIActor)
			{
				if (!LocalPOIActor->CurrentSpawnTroops.IsEmpty())
				{
					CommonSpawnFeedDoUpdateFeedingCapacity(LocalPOIActor->CurrentSpawnTroops);
				}
			}
		}
	} while (false);
}

void UNeonAISpawnEntryState::NestSpawnStateReset()
{
	//if (this->SpawnEntry.GenerationType != EGenerationType::NestSpawn)
	//{
	//	return;
	//}
	UWorld* World = GetWorld();
	verifyf(World, TEXT("[lvzx] UNeonAISpawnEntryState.NestSpawnStateReset: World is null pointer!"));
	if (World)
	{
		ANeonAISpawnPOIActor* LocalPOIActor = Cast<ANeonAISpawnPOIActor>(this->GetOuter());
		if (!LocalPOIActor)
		{
			return;
		}
		for (FEnemySpawnData& LocalSpawnData : this->SpawnEntry.EnemySpawnDatas)
		{
			//const TStaticArray<EGenerationType, 2> LocalGenerationTypes = { LocalSpawnData.GenerationType, this->SpawnEntry.GenerationType, }; // LocalSpawnData.GenerationType; //
			////const int32 TypesLength = UE_ARRAY_COUNT(LocalGenerationTypes);
			//for (int32 TypesIndex = 0; TypesIndex < LocalGenerationTypes.Num(); ++TypesIndex)
			//{
			//	EGenerationType LocalGenerationType = LocalGenerationTypes[TypesIndex];
			//	if (!LocalSpawnData.SpawnInPoints.IsEmpty() && LocalGenerationType == EGenerationType::NestSpawn)
			//	{
			//		LocalSpawnData.CurrentSpawnPoints =
			//	}
			//}
			//重新计算巢虫
			LocalSpawnData.CurrentSpawnPoints.Empty();
			if(!LocalSpawnData.SpawnInPoints.IsEmpty() && LocalSpawnData.GenerationType == EGenerationType::NestSpawn)
			{
				LocalSpawnData.CurrentSpawnPoints = LocalSpawnData.SpawnInPoints.Array();
			}
			else
			{
				if (this->SpawnEntry.GenerationType == EGenerationType::NestSpawn)
				{
					if(!this->SpawnEntry.SpawnInPoints.IsEmpty())
					{					
						LocalSpawnData.CurrentSpawnPoints = this->SpawnEntry.SpawnInPoints.Array();
					}
					else
					{
						LocalSpawnData.CurrentSpawnPoints = LocalPOIActor->SpawnInPoints.Array();
					}
				}
				else
				{
					continue;
				}
			}

			if (!LocalSpawnData.CurrentSpawnPoints.IsEmpty())
			{
				for (auto Jt = LocalSpawnData.CurrentSpawnPoints.CreateIterator(); Jt; ++Jt)
				{
					ANeonAISpawnPoint* SpawnPoint = *Jt;
					if (!SpawnPoint || !INeonAISpawnableInterface::Execute_IsActive(SpawnPoint))
					{
						continue;
					}
					ACharacter* LocalPawnNearest = nullptr;
					float LocalPawnNearestDistance = SpawnPoint->PlayerWithinRadius;
					for (auto It = World->GetPlayerControllerIterator(); It; It++)
					{
						APlayerController* LocalPC = It->Get();

						ACharacter* LocalPawn = LocalPC ? Cast<ACharacter>(LocalPC->GetPawn()) : nullptr;
						if (!LocalPawn)
						{
							continue;
						}
						float TestDistance = (SpawnPoint->GetActorLocation() - LocalPawn->GetActorLocation()).Size();
						if (TestDistance <= LocalPawnNearestDistance)
						{
							LocalPawnNearest = LocalPawn;
							LocalPawnNearestDistance = TestDistance;
						}
					}
					if (!LocalPawnNearest)
					{
						Jt.RemoveCurrentSwap();
					}
				}
				ShuffleArray(LocalSpawnData.CurrentSpawnPoints);
				int32 LocalNestSpawnCount = FMath::RandRange(this->SpawnEntry.NestSpawnCountMin, this->SpawnEntry.NestSpawnCountMax);
				if (LocalNestSpawnCount < 0)
				{
					LocalNestSpawnCount = 0;
				}
				LocalSpawnData.NestSpawnCountNow = FMath::Min(LocalNestSpawnCount, LocalSpawnData.CurrentSpawnPoints.Num());
				//if (NestSpawnCountNow > 0 && NestSpawnCountNow < LocalSpawnData.CurrentSpawnPoints.Num())
				//{
				//	LocalSpawnData.CurrentSpawnPoints.SetNum(NestSpawnCountNow, EAllowShrinking::No);
				//}
			}
		}
	}
}

void UNeonAISpawnEntryState::NestSpawnStateCheck()
{
	for (FEnemySpawnData& LocalSpawnData : this->SpawnEntry.EnemySpawnDatas)
	{
		if (!LocalSpawnData.CurrentSpawnPoints.IsEmpty())
		{
			int32 LocalNestSpawnCount = FMath::Min(LocalSpawnData.NestSpawnCountNow, LocalSpawnData.CurrentSpawnPoints.Num());
			for (auto Jt = LocalSpawnData.CurrentSpawnPoints.CreateIterator(); Jt.GetIndex() < LocalNestSpawnCount; ++Jt)
			{
				ANeonAISpawnPoint* SpawnPoint = *Jt;
				if (!SpawnPoint || !INeonAISpawnableInterface::Execute_IsActive(SpawnPoint))
				{
					Jt.RemoveCurrentSwap();
					LocalNestSpawnCount = FMath::Min(LocalNestSpawnCount, LocalSpawnData.CurrentSpawnPoints.Num());
				}
			}
			LocalSpawnData.NestSpawnCountNow = LocalNestSpawnCount;
		}
	}
}

void UNeonAISpawnEntryState::ResetCurrentState()
{
	//if (!SpawnEntry)
	//{
	//	NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("[lvzx] UNeonAISpawnEntryState.ResetCurrentState: SpawnEntry is null pointer."));
	//	return;
	//}
	this->DelayTimeNow = FMath::RandRange(SpawnEntry.DelayTimeMin, SpawnEntry.DelayTimeMax);
	if (this->SpawnEntry.bIsDelayTimeWithPrev && this->PrevState)
	{
		this->DelayTimeNow += this->PrevState->DelayTimeNow;
	}
	this->LifeTimeNow = SpawnEntry.LifeTime;
	this->CapacityNow = 0;
	this->CapacityOnceSpawnNow = 0;
	if (this->SpawnEntry.bNotRandomGenerationInterval)
	{
		//float LocalAverageNow = this->SpawnEntry.CapacityOnceSpawn > 0
		//	? this->SpawnEntry.GenerationInterval / this->SpawnEntry.CapacityOnceSpawn
		//	: this->SpawnEntry.GenerationInterval;

		//this->GenerationInterval = LocalAverageNow;
		//this->GenerationIntervalNow = LocalAverageNow;

		this->GenerationInterval = this->SpawnEntry.GenerationInterval;
		this->GenerationIntervalNow = this->GenerationInterval;
	}
	else
	{
		this->GenerationInterval = FMath::RandRange(this->SpawnEntry.GenerationInterval / 2, this->SpawnEntry.GenerationInterval);
		this->GenerationIntervalNow = this->GenerationInterval;
	}
	this->InspectionFrequencyNow = FMath::RandRange(SpawnEntry.InspectionFrequency, SpawnEntry.InspectionFrequencyMax); //SpawnEntry.InspectionFrequency;//

	if (CurrentSpawnPoints.IsEmpty())
	{
		CheckAndMoveToGenerationType(SpawnEntry.SpawnInPoints, CurrentSpawnPoints);
	}

	if (CurrentSpawnAreaes.IsEmpty())
	{
		CheckAndMoveToGenerationType(SpawnEntry.SpawnInAreaes, CurrentSpawnAreaes);
	}

	if (CurrentSpawnTroops.IsEmpty())
	{
		CheckAndMoveToGenerationType(SpawnEntry.SpawnInTroops, CurrentSpawnTroops);
	}

	SpawnedAICharacters.Empty();

	AllGeneratingWeight = 0;
	for (FEnemySpawnData& LocalData : SpawnEntry.EnemySpawnDatas)
	{
		if (LocalData.CurrentSpawnPoints.IsEmpty())
		{
			CheckAndMoveToGenerationType(LocalData.SpawnInPoints, LocalData.CurrentSpawnPoints);
		}

		if (LocalData.CurrentSpawnAreaes.IsEmpty())
		{
			CheckAndMoveToGenerationType(LocalData.SpawnInAreaes, LocalData.CurrentSpawnAreaes);
		}

		if (LocalData.CurrentSpawnTroops.IsEmpty())
		{
			CheckAndMoveToGenerationType(LocalData.SpawnInTroops, LocalData.CurrentSpawnTroops);
		}

		AllGeneratingWeight += LocalData.GeneratingWeight;
	}


	NestSpawnStateReset();

#if WITH_EDITOR
	//SpawnEntryTable = NewObject<UDataTable>(this, FName("SpawnEntryTable"));
	//SpawnEntryTable->RowStruct = FNeonAISpawnEntry::StaticStruct();
	::StaticEnum<EGenerationType>();
	::StaticStruct<FNeonAISpawnEntry>();
	::StaticClass<UNeonAISpawnEntryState>();
	// 监听编辑器帧事件
	//FEditorDelegates::OnEditorTick.AddUObject(this, &ANeonAISpawnPOIActor::OnEditorTick);

#endif	//WITH_EDITOR
}

bool UNeonAISpawnEntryState::DealTrackableTick(float DeltaTime)
{
	bool bReturn = DealTrackableDelayTimeTick(DeltaTime);
	if (bReturn)
	{
		bReturn = DealTrackableLifeTimeTick(DeltaTime);
		if (bReturn)
		{
			bReturn = DealTrackableInspectionFrequencyTick(DeltaTime);
		}
		if(!bReturn)
		{
			bReturn = DealTrackableGenerationIntervalTick(DeltaTime);
		}
	}
	return bReturn;
}

bool UNeonAISpawnEntryState::DealTrackableDelayTimeTick(float DeltaTime)
{
	if (this->DelayTimeNow > 0)
	{
		this->DelayTimeNow -= DeltaTime;
		if (this->DelayTimeNow > 0)
		{
			return false;
		}
		else
		{
			this->DelayTimeNow = 0;
		}
	}
	return true;
}

bool UNeonAISpawnEntryState::DealTrackableLifeTimeTick(float DeltaTime)
{
	if (this->LifeTimeNow > 0)
	{
		this->LifeTimeNow -= DeltaTime;
		if (this->LifeTimeNow < 0)
		{
			this->LifeTimeNow = 0;
		}
		else
		{
			return true;
		}
	}
	else if (this->LifeTimeNow == -1)
	{
		return true;
	}
	return false;
}

bool UNeonAISpawnEntryState::DealTrackableSpawningTick(float DeltaTime)
{
	return false;
}

bool UNeonAISpawnEntryState::DealTrackableInspectionFrequencyTick(float DeltaTime)
{
	if (this->InspectionFrequencyNow > 0)
	{
		this->InspectionFrequencyNow -= DeltaTime;

		if (this->InspectionFrequencyNow <= 0)
		{
			this->CapacityOnceSpawnNow = 0;

			if (this->SpawnEntry.bNotRandomGenerationInterval)
			{
				//float LocalAverageNow = this->SpawnEntry.CapacityOnceSpawn > 0
				//	? this->SpawnEntry.GenerationInterval / this->SpawnEntry.CapacityOnceSpawn
				//	: this->SpawnEntry.GenerationInterval;

				//this->GenerationInterval = LocalAverageNow;
				//this->GenerationIntervalNow = LocalAverageNow;

				this->GenerationInterval = this->SpawnEntry.GenerationInterval;
				this->GenerationIntervalNow = this->GenerationInterval;
			}
			else
			{
				this->GenerationInterval = FMath::RandRange(this->SpawnEntry.GenerationInterval / 2, this->SpawnEntry.GenerationInterval);
				this->GenerationIntervalNow = this->GenerationInterval;
			}

			this->InspectionFrequencyNow = FMath::RandRange(SpawnEntry.InspectionFrequency, SpawnEntry.InspectionFrequencyMax);//SpawnEntry.InspectionFrequency;//

			NestSpawnStateReset();
			return true;
		}
	}
	return false;
}

bool UNeonAISpawnEntryState::DealTrackableGenerationIntervalTick(float DeltaTime)
{
	if (this->GenerationIntervalNow >= 0)
	{
		this->GenerationIntervalNow -= DeltaTime;
		if (this->GenerationIntervalNow < 0)
		{
			if (this->SpawnEntry.bNotRandomGenerationInterval)
			{
				//float LocalAverageNow = this->SpawnEntry.CapacityOnceSpawn > 0
				//	? this->SpawnEntry.GenerationInterval / this->SpawnEntry.CapacityOnceSpawn
				//	: this->SpawnEntry.GenerationInterval;

				//this->GenerationInterval = LocalAverageNow;
				//this->GenerationIntervalNow = LocalAverageNow;

				this->GenerationInterval = this->SpawnEntry.GenerationInterval;
				this->GenerationIntervalNow = this->GenerationInterval;
			}
			else
			{
				this->GenerationInterval = FMath::RandRange(this->SpawnEntry.GenerationInterval / 2, this->SpawnEntry.GenerationInterval);
				this->GenerationIntervalNow = this->GenerationInterval;
			}
			return true;
		}
	}
	return false;
}

bool UNeonAISpawnEntryState::DealTrackableGenerationWidthTick(float DeltaTime)
{
	bool bResult = false;
	if (this->SpawnEntry.GenerationWidth > 0)
	{
		if (GenerationWidthLastPawn)
		{
			ULyraHealthComponent* HealthComponent = GenerationWidthLastPawn->GetHealthComponent();
			if (HealthComponent)
			{
				float LocalHealthTest = HealthComponent->GetHealthNormalized();
				if (LocalHealthTest > 0)
				{

				}
				else
				{
					bResult = true;
				}
			}
		}
		else
		{
			bResult = true;
		}
	}
	return bResult;
}

bool UNeonAISpawnEntryState::TestUpdateSpawnCapacity(const FEnemySpawnData& SpawnData, bool bUpdateValue)
{
	int32 LocalCapacityOnceSpawn = this->CapacityOnceSpawnNow + SpawnData.CapacityWeight;
	int32 LocalCapacity = this->CapacityNow + SpawnData.CapacityWeight;
	do
	{
		if (LocalCapacityOnceSpawn <= SpawnEntry.CapacityOnceSpawn && LocalCapacity <= SpawnEntry.Capacity)
		{
			ANeonAISpawnPOIActor* LocalPOIActor = Cast<ANeonAISpawnPOIActor>(this->GetOuter());
			if (LocalPOIActor)
			{
				int32 LocalPOICapacity = LocalPOIActor->POICapacityNow + SpawnData.CapacityWeight;
				if (LocalPOICapacity <= LocalPOIActor->POICapacity)
				{
					if (bUpdateValue)
					{
						LocalPOIActor->POICapacityNow = LocalPOICapacity;
					}
				}
				else
				{
					return false;
				}
			}
			if (bUpdateValue)
			{
				this->CapacityOnceSpawnNow = LocalCapacityOnceSpawn;
				this->CapacityNow = LocalCapacity;
			}
			return true;
		}
	} while (false);
	return false;
}

bool UNeonAISpawnEntryState::UpdateSpawnCapacityOnceSpawn(const FEnemySpawnData& SpawnData)
{
	return false;
}

void UNeonAISpawnEntryState::OnSpawnedAIDead(ACharacter* Character)
{
	TObjectPtr<ANeonAICharacter> AICharacter = Cast<ANeonAICharacter>(Character);
	if (AICharacter)
	{
		int32 SpawnedCapacity;
		if (SpawnedAICharacters.RemoveAndCopyValue(AICharacter, SpawnedCapacity))
		{
			this->CapacityNow -= SpawnedCapacity;
			if (this->CapacityNow < 0)
			{
				this->CapacityNow = 0;
			}
			/* 2025.4.22 死了不刷新容量
			this->CapacityOnceSpawnNow -= SpawnedCapacity;
			if (this->CapacityOnceSpawnNow < 0)
			{
				this->CapacityOnceSpawnNow = 0;
			}
			*/
			ANeonAISpawnPOIActor* LocalPOIActor = Cast<ANeonAISpawnPOIActor>(this->GetOuter());
			if (LocalPOIActor)
			{
				LocalPOIActor->POICapacityNow -= SpawnedCapacity;
				if (LocalPOIActor->POICapacityNow < 0)
				{
					LocalPOIActor->POICapacityNow = 0;
				}
			}
		}
	}
}

void UNeonAISpawnEntryState::OnAICharacterDestroy(AActor* DestroyedActor)
{
	OnSpawnedAIDead(Cast<ACharacter>(DestroyedActor));
}

//void ANeonAISpawnPOIActor::OnSpawnedAIDead(ACharacter* Character)
//{
//	TObjectPtr<ANeonAICharacter> AICharacter = Cast<ANeonAICharacter>(Character);
//	if (AICharacter)
//	{
//	}
//}

bool ANeonAISpawnPOIActor::IsIsActiveSpawn() const
{
	return this->IsActive();
}

bool ANeonAISpawnPOIActor::IsHasSpawnEntrySelectGroups() const
{
	return !SpawnEntrySelectGroups.IsEmpty();
}

// Sets default values
ANeonAISpawnPOIActor::ANeonAISpawnPOIActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	//bReplicates = true;
}

#if WITH_EDITOR

//#define CHECK_AND_FIX_VALUE(CheckValueType, MinValue, MaxVaule) \
//CheckValueType BODY_MACRO_COMBINE(__Prev, MinValue); \
//CheckValueType BODY_MACRO_COMBINE(__Prev, MaxVaule); \
//

void ANeonAISpawnPOIActor::CheckAssets(bool IsPostLoad)
{
	auto DoReferencedPOIActors = [&]<typename T>(const TSet<T>&SpawnArray)
	{
		for (T ReferencedActor : SpawnArray)
		{
			if (ReferencedActor)
			{
				//ReferencedActor->ReferencedPOIActors.Empty();
				ReferencedActor->ReferencedPOIActors.Add(this);
				//auto ParentActor = ReferencedActor->GetParentActor();
				//NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("[lvzx] ParentActor ReferencedPOIActors: %s"), ParentActor == nullptr ? TEXT("null") : *ParentActor->GetName());
			}
		}
	};

	//CheckAndFixValue(PrevSpawnEntryEnableCountMin, SpawnEntryEnableCountMin, PrevSpawnEntryEnableCountMax, SpawnEntryEnableCountMax);

	//CheckAndFixValue(PrevRandomSpawnEntryEnableCountTimeMin, RandomSpawnEntryEnableCountTimeMin, PrevRandomSpawnEntryEnableCountTimeMax, RandomSpawnEntryEnableCountTimeMax);
	if (!IsPostLoad)
	{
		if (!SpawnEntrySelectGroups.IsEmpty())
		{
			for (auto Jt = SpawnEntrySelectGroups.CreateIterator(); Jt; ++Jt)
			{
				FNeonAISpawnEntryNameGroup& CheckEntryGroup = *Jt;
				CheckEntryGroup.CheckFix_SpawnEntryCurrentTimeMinSpawnEntryCurrentTimeMax();
				CheckEntryGroup.CheckFix_SpawnEntryCurrentCountMinSpawnEntryCurrentCountMax();
				for (auto It = CheckEntryGroup.EntryNames.CreateIterator(); It; ++It)
				{
					const FName& CheckName = *It;
					if (CheckName != FName("None"))
					{
						if (!SpawnEntryMap.Contains(CheckName))
						{
							//It.RemoveCurrentSwap();

							FText LocalErrorText = FText::Format(LOCTEXT("CheckNameGroupError", "Not Found <{0}> Of Spawn Entry in Group: {1} x {2} !"), FText::FromName(CheckName), FText::AsNumber(Jt.GetIndex()), FText::AsNumber(It.GetIndex()));
							// 1. 创建通知配置
							FNotificationInfo Info(LocalErrorText);
							//Info.bUseLargeFont = true; // 使用大字体
							Info.ExpireDuration = 2.0f; // 2秒后自动消失
							Info.bFireAndForget = true; // 不要求用户交互

							//// 2. 可选：添加交互按钮
							//Info.ButtonDetails.Emplace(
							//	LOCTEXT("OKButton", "确定"),
							//	FSimpleDelegate::CreateLambda([]() { /* 点击按钮的逻辑 */ })
							//);

							// 3. 显示通知
							FSlateNotificationManager::Get().AddNotification(Info);
						}
					}
				}
			}
		}
	}
	for (TPair<FName, FNeonAISpawnEntry>& LocalEntryPair : SpawnEntryMap)
	{
		FNeonAISpawnEntry& LocalEntry = LocalEntryPair.Value;

		//+++校验数据并更正
		LocalEntry.CheckFix_InspectionFrequencyInspectionFrequencyMax();

		if (LocalEntry.LifeTime >= 0)
		{
			LocalEntry.LifeTime = FMath::Max(LocalEntry.LifeTime, LocalEntry.GenerationInterval);
		}

		LocalEntry.InspectionFrequency = FMath::Max(LocalEntry.InspectionFrequency, LocalEntry.GenerationInterval);
		LocalEntry.InspectionFrequencyMax = FMath::Max(LocalEntry.InspectionFrequency, LocalEntry.InspectionFrequencyMax);

		LocalEntry.CheckFix_DelayTimeMinDelayTimeMax();
				  
		LocalEntry.CheckFix_MinDistanceToPlayerMaxDistanceToPlayer();
				  
		LocalEntry.CheckFix_NestSpawnCountMinNestSpawnCountMax();

		LocalEntry.CheckFix_FarFormPlayerRangeMinFarFormPlayerRangeMax();

		if (LocalEntry.CapacityOnceSpawn < 1)
		{
			LocalEntry.CapacityOnceSpawn = 1;
		}

		if (IsPostLoad)
		{
			switch (LocalEntry.GenerationType)
			{
			case EGenerationType::POIArea:
			{
				//CheckAndMoveToGenerationType(LocalEntry.SpawnAreaes, LocalEntry.SpawnInAreaes);
				//LocalEntry.SpawnPoints.Empty();
				LocalEntry.SpawnInPoints.Empty();
				//LocalEntry.SpawnTroops.Empty();
				LocalEntry.SpawnInTroops.Empty();
				break;
			}
			case EGenerationType::SpawnPoint:
			{
				//CheckAndMoveToGenerationType(LocalEntry.SpawnPoints, LocalEntry.SpawnInPoints);
				//LocalEntry.SpawnAreaes.Empty();
				LocalEntry.SpawnInAreaes.Empty();
				//LocalEntry.SpawnTroops.Empty();
				LocalEntry.SpawnInTroops.Empty();
				break;
			}
			case EGenerationType::Troop:
			{
				//CheckAndMoveToGenerationType(LocalEntry.SpawnTroops, LocalEntry.SpawnInTroops);
				//LocalEntry.SpawnAreaes.Empty();
				LocalEntry.SpawnInAreaes.Empty();
				//LocalEntry.SpawnPoints.Empty();
				LocalEntry.SpawnInPoints.Empty();
				break;
			}
			case EGenerationType::Initialize:
			{
				verifyf(false, TEXT("[lvzx] EGenerationType Not Implement Exception : GenerationType = %d"), LocalEntry.GenerationType);
				break;
			}
			case EGenerationType::NearThePlayer:
			{
				break;
			}
			case EGenerationType::RequestSupport:
			{
				//verifyf(false, TEXT("[lvzx] EGenerationType Not Implement Exception : GenerationType = %d"), LocalEntry.GenerationType);
				break;
			}
			case EGenerationType::NestSpawn:
			{
				break;
			}
			default:
			{
				verifyf(false, TEXT("[lvzx] EGenerationType Error : Unknow GenerationType = %d"), LocalEntry.GenerationType);
				break;
			}
			}
		}
		
		const UNeonAIBehaviorSettings* DefaultSetting = GetDefault<UNeonAIBehaviorSettings>();
		if (DefaultSetting)
		{
			for (FEnemySpawnData& LocalEnemySpawnData : LocalEntry.EnemySpawnDatas)
			{
				LocalEnemySpawnData.bIsShowPawnClass = !LocalEnemySpawnData.SpawnDataTag.IsValid();
				LocalEnemySpawnData.bIsShowActorData = LocalEnemySpawnData.bIsShowPawnClass & !LocalEnemySpawnData.PawnClass;
				LocalEnemySpawnData.bIsShowForceSearchDistance = LocalEnemySpawnData.Behavior == DefaultSetting->BehaviorForceSearchTag;
			}
		}

		//---校验数据并更正

		DoReferencedPOIActors(LocalEntry.SpawnInPoints);
		DoReferencedPOIActors(LocalEntry.SpawnInAreaes);
		DoReferencedPOIActors(LocalEntry.SpawnInTroops);

		for (const FEnemySpawnData& LocalSpawnData : LocalEntry.EnemySpawnDatas)
		{
			DoReferencedPOIActors(LocalSpawnData.SpawnInPoints);
			DoReferencedPOIActors(LocalSpawnData.SpawnInAreaes);
			DoReferencedPOIActors(LocalSpawnData.SpawnInTroops);
		}
	}

	//+++校验数据并更正

	//if (!this->SpawnPoints.IsEmpty())
	//{
	//	this->SpawnInPoints.Append(this->SpawnPoints);
	//}
	////this->CurrentSpawnPoints = this->SpawnInPoints.Array();

	//if (!this->SpawnAreaes.IsEmpty())
	//{
	//	this->SpawnInAreaes.Append(this->SpawnAreaes);
	//}
	////this->CurrentSpawnAreaes = this->SpawnInAreaes.Array();

	//if (!this->SpawnTroops.IsEmpty())
	//{
	//	this->SpawnInTroops.Append(this->SpawnTroops);
	//}
	////this->CurrentSpawnTroops = this->SpawnInTroops.Array();

	//---校验数据并更正

	DoReferencedPOIActors(this->SpawnInPoints);
	DoReferencedPOIActors(this->SpawnInAreaes);
	DoReferencedPOIActors(this->SpawnInTroops);

	if (SpawnEntryTable)
	{
		if (SpawnEntryTable->RowStruct->IsChildOf(FNeonAISpawnEntry::StaticStruct()))
		{
			//auto LocalMapping = SpawnEntryTable->GetRowMap();
			//for (const TPair<FName, uint8*>& LocalEntryPair : LocalMapping)
			//{
			//	const FName& LocalEntryName = LocalEntryPair.Key;
			//	FNeonAISpawnEntry* LocalEntry = reinterpret_cast<FNeonAISpawnEntry*>(LocalEntryPair.Value);
			//	SpawnEntryMapping.Add(LocalEntryName, LocalEntry);
			//}
			//SpawnEntryMapping = reinterpret_cast<TMap<FName, FNeonAISpawnEntry*>&>(LocalMapping);
		}
		else
		{
			NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] Only use FNeonAISpawnEntry class type!"));
			SpawnEntryTable = nullptr;
		}
	}
}

void ANeonAISpawnPOIActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	DrawReferenceActorsDebugLine();
}

void ANeonAISpawnPOIActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	CheckAssets();
	DrawReferenceActorsDebugLine();
}

void ANeonAISpawnPOIActor::PushSelectionToProxies()
{
	Super::PushSelectionToProxies();
	CheckAssets();
	DrawReferenceActorsDebugLine();
}

void ANeonAISpawnPOIActor::DrawReferenceActorsDebugLine()
{
	FlushPersistentDebugLines(GetWorld());
	if (!IsSelectedInEditor())
	{
		return;
	}

	for (const TPair<FName, FNeonAISpawnEntry>& LocalEntryPair : SpawnEntryMap)
	{
		const FNeonAISpawnEntry& LocalEntry = LocalEntryPair.Value;

		ANeonAIBasePOIActor::DrawReferenceSpawnPointLines<TSet>(this, LocalEntry.SpawnInPoints);
		ANeonAIBasePOIActor::DrawReferenceSpawnAreaLines<TSet>(this, LocalEntry.SpawnInAreaes);
		ANeonAIBasePOIActor::DrawReferenceSpawnTroopLines<TSet>(this, LocalEntry.SpawnInTroops);

		for (const FEnemySpawnData& LocalSpawnData : LocalEntry.EnemySpawnDatas)
		{
			ANeonAIBasePOIActor::DrawReferenceSpawnPointLines<TSet>(this, LocalSpawnData.SpawnInPoints);
			ANeonAIBasePOIActor::DrawReferenceSpawnAreaLines<TSet>(this, LocalSpawnData.SpawnInAreaes);
			ANeonAIBasePOIActor::DrawReferenceSpawnTroopLines<TSet>(this, LocalSpawnData.SpawnInTroops);
		}
	}
	ANeonAIBasePOIActor::DrawReferenceSpawnPointLines<TSet>(this, this->SpawnInPoints);
	ANeonAIBasePOIActor::DrawReferenceSpawnAreaLines<TSet>(this, this->SpawnInAreaes);
	ANeonAIBasePOIActor::DrawReferenceSpawnTroopLines<TSet>(this, this->SpawnInTroops);
}

#endif //WITH_EDITOR


void ANeonAISpawnPOIActor::SelectReferenceActors()
{
#if WITH_EDITORONLY_DATA
	// 选择指定的 Actor
	UEditorActorSubsystem* EditorActorSubsystem = GEditor->GetEditorSubsystem<UEditorActorSubsystem>();
	if (EditorActorSubsystem)
	{
		TArray<AActor*> ActorsToSelect;
		ActorsToSelect.Add(this);

		auto DoAddReferencedFunction = [&]<typename T>(const TSet<T>& SpawnArray)
		{
			for (AActor* ReferencedActor : SpawnArray)
			{
				if (ReferencedActor)
				{
					ActorsToSelect.Add(ReferencedActor);
				}
			}
		};

		for (const TPair<FName, FNeonAISpawnEntry>& LocalEntryPair : SpawnEntryMap)
		{
			const FNeonAISpawnEntry& LocalEntry = LocalEntryPair.Value;

			DoAddReferencedFunction(LocalEntry.SpawnInPoints);
			DoAddReferencedFunction(LocalEntry.SpawnInAreaes);
			DoAddReferencedFunction(LocalEntry.SpawnInTroops);

			for (const FEnemySpawnData& LocalSpawnData : LocalEntry.EnemySpawnDatas)
			{
				DoAddReferencedFunction(LocalSpawnData.SpawnInPoints);
				DoAddReferencedFunction(LocalSpawnData.SpawnInAreaes);
				DoAddReferencedFunction(LocalSpawnData.SpawnInTroops);
			}
		}

		DoAddReferencedFunction(this->SpawnInPoints);
		DoAddReferencedFunction(this->SpawnInAreaes);
		DoAddReferencedFunction(this->SpawnInTroops);

		return EditorActorSubsystem->SetSelectedLevelActors(ActorsToSelect);
	}
#endif // WITH_EDITORONLY_DATA
}


// Called when the game starts or when spawned
void ANeonAISpawnPOIActor::BeginPlay()
{
	SpawnEntryStateAlls.Empty();
	for (const TPair<FName, FNeonAISpawnEntry>& LocalEntryPair : SpawnEntryMap)
	{
		const FName& LocalEntryName = LocalEntryPair.Key;
		const FNeonAISpawnEntry& LocalEntry = LocalEntryPair.Value;
		InternalCreateEntryState(SpawnEntryStateAlls, LocalEntryName, LocalEntry);
	}

	if (!bIgnoreSpawnEntryTable && SpawnEntryTable)
	{
		// 读取所有行数据
		for (const TPair<FName, uint8*>& LocalEntryPair : SpawnEntryTable->GetRowMap())
		{
			const FName& LocalEntryName = LocalEntryPair.Key;
			const FNeonAISpawnEntry& LocalEntry = *reinterpret_cast<FNeonAISpawnEntry*>(LocalEntryPair.Value);
			InternalCreateEntryState(SpawnEntryStateAlls, LocalEntryName, LocalEntry);
		}
		//<FNeonAISpawnEntry*> SpawnEntryAlls;
		//SpawnEntryTable->GetAllRows(TEXT("SpawnEntryAlls"), SpawnEntryAlls);
		//for (FNeonAISpawnEntry* LocalEntryPtr : SpawnEntryAlls)
		//{
		//	const FNeonAISpawnEntry& LocalEntry = *LocalEntryPtr;
		//	InternalCreateEntryState(SpawnEntryStateAlls, LocalEntry);
		//}
	}

	if (!SpawnEntrySelectGroups.IsEmpty())
	{
		for (auto Jt = SpawnEntrySelectGroups.CreateIterator(); Jt; ++Jt)
		{
			FNeonAISpawnEntryNameGroup& CheckNameGroup = *Jt;
			for (auto It = CheckNameGroup.EntryNames.CreateIterator(); It; ++It)
			{
				const FName& CheckName = *It;
				// (CheckName != FName("None"))
				//
					if (!SpawnEntryMap.Contains(CheckName))
					{
						It.RemoveCurrentSwap();
					}
				//}
			}
		}
	}

	Super::BeginPlay();

	if (bIsActive)
	{
		SetActiveInternal(true);
	}
}

void ANeonAISpawnPOIActor::PostLoad()
{
	Super::PostLoad();
#if WITH_EDITOR
	CheckAssets(true);
#endif
}

// Called every frame
void ANeonAISpawnPOIActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	DealTrackableSpawnEntry(DeltaTime);
}

bool ANeonAISpawnPOIActor::IsActive_Implementation() const
{
	return this->bIsActive;
}

void ANeonAISpawnPOIActor::SetActive_Implementation(bool bActive)
{
	NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] ANeonAISpawnPOIActor::SetActive bActive: %d"), bActive);
	if (this->bIsActive != bActive)
	{
		SetActiveInternal(bActive);
	}
}

void ANeonAISpawnPOIActor::SetActiveInternal(bool bActive)
{
	const bool bRoleAuthority = HasAuthority();

	NEON_UE_LOG(this, LogNeonAISpawn, Log, TEXT("[lvzx] ANeonAISpawnPOIActor::SetActiveInternal bActive: %d bRoleAuthority: %d"), bActive, bRoleAuthority);

	if (!bRoleAuthority)
	{
		return;
	}

	for (UNeonAISpawnEntryState* LocalEntryState : SpawnEntryStateAlls)
	{
		LocalEntryState->ResetCurrentState();
	}

	if (CurrentSpawnPoints.IsEmpty())
	{
		CheckAndMoveToGenerationType(SpawnInPoints, CurrentSpawnPoints);
	}

	if (CurrentSpawnAreaes.IsEmpty())
	{
		CheckAndMoveToGenerationType(SpawnInAreaes, CurrentSpawnAreaes);
	}

	if (CurrentSpawnTroops.IsEmpty())
	{
		CheckAndMoveToGenerationType(SpawnInTroops, CurrentSpawnTroops);
	}

	this->bIsActive = bActive;
	this->POICapacityNow = 0;
	this->bIsPause = false;
	GroupSpawnEntryCurrentIndex = INDEX_NONE;
	GroupSpawnEntryCurrentTimeNow = 0;
	SpawnEntryStateSelects.Empty();
}

void ANeonAISpawnPOIActor::SetPause_Implementation(bool bPause)
{
	this->bIsPause = bPause;
}

UNeonAISpawnEntryState* ANeonAISpawnPOIActor::InternalCreateEntryState(TArray<TObjectPtr<UNeonAISpawnEntryState>>& AddtionArray, const FName& LocalEntryName, const FNeonAISpawnEntry& LocalEntry)
{
	UNeonAISpawnEntryState* NewState = nullptr;
	if (LocalEntry.bIsEnable && !LocalEntry.EnemySpawnDatas.IsEmpty())
	{
		NewState = NewObject<UNeonAISpawnEntryState>(this);
		checkf(NewState, TEXT("[lvzx] Create UNeonAISpawnEntryState Failed? eg: OurOfMemory, Kill By Antivirus Software, Firewall, ..."));
		NewState->SpawnEntryName = LocalEntryName;
		NewState->SpawnEntry = LocalEntry;
		NewState->SpawnEntry.EnemySpawnDatas = LocalEntry.EnemySpawnDatas;
		if (!AddtionArray.IsEmpty())
		{
			NewState->PrevState = AddtionArray.Last();
			if (NewState->PrevState)
			{
				NewState->PrevState->NextState = NewState;
			}
		}
		AddtionArray.Add(NewState);
	}
	return NewState;
}

bool ANeonAISpawnPOIActor::DealTrackableSpawnEntryGroup(float DeltaTime)
{
	if (!SpawnEntrySelectGroups.IsEmpty())
	{
		if (GroupSpawnEntryCurrentTimeNow >= 0)
		{
			GroupSpawnEntryCurrentTimeNow -= DeltaTime;
			if (GroupSpawnEntryCurrentTimeNow < 0)
			{
				switch (RunSelectGroupType)
				{
				case ESelectGroupType::Random:
				{
					for (int32 RandomCount = 0, LocalCurrentIndex = -1; RandomCount < SpawnEntrySelectGroups.Num(); RandomCount++)
					{
						LocalCurrentIndex = FMath::RandHelper(SpawnEntrySelectGroups.Num());
						if (LocalCurrentIndex != GroupSpawnEntryCurrentIndex)
						{
							GroupSpawnEntryCurrentIndex = LocalCurrentIndex;
							break;
						}
					}
					break;
				}
				case ESelectGroupType::Order:
				{
					if (GroupSpawnEntryCurrentIndex < SpawnEntrySelectGroups.Num())
					{
						GroupSpawnEntryCurrentIndex++;
					}
					break;
				}
				case ESelectGroupType::Loop:
				{
					GroupSpawnEntryCurrentIndex = ++GroupSpawnEntryCurrentIndex % SpawnEntrySelectGroups.Num();
					break;
				}
				}

				SpawnEntryStateSelects.Empty();
				if (GroupSpawnEntryCurrentIndex >= 0 && GroupSpawnEntryCurrentIndex < SpawnEntrySelectGroups.Num())
				{
					const FNeonAISpawnEntryNameGroup& SpawnEntryNameGroupNow = SpawnEntrySelectGroups[GroupSpawnEntryCurrentIndex];
					GroupSpawnEntryCurrentTimeNow = FMath::RandRange(SpawnEntryNameGroupNow.SpawnEntryCurrentTimeMin, SpawnEntryNameGroupNow.SpawnEntryCurrentTimeMax);

					for (UNeonAISpawnEntryState* LocalEntryState : SpawnEntryStateAlls)
					{
						checkf(LocalEntryState, TEXT("[lvzx] UNeonAISpawnEntryState <LocalEntryState> is null pointer!"));
						if (SpawnEntryNameGroupNow.EntryNames.Contains(LocalEntryState->SpawnEntryName))
						{
							if (SpawnEntryNameGroupNow.bIsResetStateEveryone)
							{
								LocalEntryState->ResetCurrentState();
							}
							SpawnEntryStateSelects.Add(LocalEntryState);					
						}
					}

					ShuffleArray(SpawnEntryStateSelects);

					int32 SelectsLength = SpawnEntryStateSelects.Num();
					int32 LocalCountMin = FMath::Min((int32)SpawnEntryNameGroupNow.SpawnEntryCurrentCountMin, SelectsLength);
					int32 LocalCountMax = FMath::Min((int32)SpawnEntryNameGroupNow.SpawnEntryCurrentCountMax, SelectsLength);

					int32 LocalSpawnEntryCurrentCount = FMath::RandRange(LocalCountMin, LocalCountMax);
					if (LocalSpawnEntryCurrentCount > 0 && LocalSpawnEntryCurrentCount < SelectsLength)
					{
						SpawnEntryStateSelects.SetNum(LocalSpawnEntryCurrentCount, EAllowShrinking::No);
					}
				}
			}
		}
		return true;
	}
	return false;
}

bool ANeonAISpawnPOIActor::DealTrackableSpawnEntry(float DeltaTime)
{
	const bool bRoleAuthority = HasAuthority();
	if (bRoleAuthority && bIsActive)
	{
		if (this->bIsPause)
		{
			return false;
		}

		int32 LocalAllEntryCapacity = 0;
		for (UNeonAISpawnEntryState* LocalEntryState : SpawnEntryStateAlls)
		{
			checkf(LocalEntryState, TEXT("[lvzx] UNeonAISpawnEntryState <LocalEntryState> is null pointer!"));
			LocalAllEntryCapacity += LocalEntryState->CapacityNow;
		}
		if (LocalAllEntryCapacity < this->POICapacity)
		{
			this->POICapacityNow = LocalAllEntryCapacity;
		}
		bool bIsHasGroup = DealTrackableSpawnEntryGroup(DeltaTime);

		const TArray<TObjectPtr<UNeonAISpawnEntryState>>& LocalSpawnEntryStates = bIsHasGroup ? SpawnEntryStateSelects : SpawnEntryStateAlls;

		for (UNeonAISpawnEntryState* LocalEntryState : LocalSpawnEntryStates)
		{
			checkf(LocalEntryState, TEXT("[lvzx] UNeonAISpawnEntryState <LocalEntryState> is null pointer!"));
					
			if (!LocalEntryState->SpawnEntry.bIsEnable)
			{
				continue;
			}
			//int32 SpawnCount = 0;
			//const int32 SpawnCountMax = 100; //防止死循环最大测试刷怪次数
			do
			{
				int32 SpawnDataLength = LocalEntryState->SpawnEntry.EnemySpawnDatas.Num();
				if(SpawnDataLength)
				{
					if (!LocalEntryState->DealTrackableTick(DeltaTime))
					{
						continue;
					}

					int32 RandomSpawnDataIndex = FMath::RandHelper(SpawnDataLength);
					const FEnemySpawnData& LocalSpawnData = LocalEntryState->SpawnEntry.EnemySpawnDatas[RandomSpawnDataIndex];

					bool bTestPass = LocalEntryState->TestUpdateSpawnCapacity(LocalSpawnData, false);
					if (!bTestPass)
					{
						break;
					}
					const TStaticArray<EGenerationType, 2> LocalGenerationTypes = { LocalSpawnData.GenerationType, LocalEntryState->SpawnEntry.GenerationType, }; // LocalSpawnData.GenerationType; //
					//const int32 TypesLength = UE_ARRAY_COUNT(LocalGenerationTypes);

					//TStaticArray<int32, 1> sssss = {0,1,2,};

					for (int32 TypesIndex = 0; TypesIndex < LocalGenerationTypes.Num(); ++TypesIndex)
					{
						EGenerationType LocalGenerationType = LocalGenerationTypes[TypesIndex];
						switch (LocalGenerationType)
						{
						case EGenerationType::RequestSupport:
						{
							DealTrackableRequestSupport(LocalEntryState);
							break;
						}
						}
					}


					float TestGeneratingWeight = FMath::FRand();
					float LocalGeneratingWeight = LocalSpawnData.GeneratingWeight / LocalEntryState->AllGeneratingWeight;
					verify(LocalGeneratingWeight <= 1);
					if (LocalGeneratingWeight > 1)
					{
						NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("[lvzx] ANeonAISpawnPOIActor::DealTrackableSpawnEntry LocalGeneratingWeight > 1 : %f"), LocalGeneratingWeight);
					}
					//符合权重百分比就刷怪
					if (LocalGeneratingWeight >= TestGeneratingWeight)
					{
						FNeonAISpawnResult Result;

						for(int32 TypesIndex = 0; TypesIndex < LocalGenerationTypes.Num(); ++TypesIndex)
						{
							EGenerationType LocalGenerationType = LocalGenerationTypes[TypesIndex];
							switch (LocalGenerationType)
							{
							case EGenerationType::POIArea:
							{
								Result = DealTrackableSpawnAreaes(LocalEntryState, LocalSpawnData);
								break;
							}
							case EGenerationType::SpawnPoint:
							{
								Result = DealTrackableSpawnPoints(LocalEntryState, LocalSpawnData);
								break;
							}
							case EGenerationType::Troop:
							{
								Result = DealTrackableSpawnTroop(LocalEntryState, LocalSpawnData);
								break;
							}
							case EGenerationType::Initialize:
							{
								verifyf(false, TEXT("[lvzx] EGenerationType Not Implement Exception : GenerationType = %d"), LocalEntryState->SpawnEntry.GenerationType);
								break;
							}
							case EGenerationType::NearThePlayer:
							{
								Result = DealTrackableSpawnNearThePlayer(LocalEntryState, LocalSpawnData);
								break;
							}
							case EGenerationType::RequestSupport:
							{
								Result = DealTrackableRequestSupport(LocalEntryState, LocalSpawnData);
								break;
							}
							case EGenerationType::NestSpawn:
							{
								Result = DealTrackableSpawnNest(LocalEntryState, LocalSpawnData);
								break;
							}
							default:
							{
								verifyf(false, TEXT("[lvzx] EGenerationType Error : Unknow GenerationType = %d"), LocalEntryState->SpawnEntry.GenerationType);
								break;
							}
							}

							if (Result.SpawnSuccess && Result.Pawn)
							{
								LocalEntryState->SpawnFeedDoAllUpdateFeedingCapacity();

								LocalEntryState->TestUpdateSpawnCapacity(LocalSpawnData, true);

								ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Result.Pawn);
								if (AICharacter)
								{
									AICharacter->OnCharacterDeath.AddUniqueDynamic(LocalEntryState, &UNeonAISpawnEntryState::OnSpawnedAIDead);
								}
								LocalEntryState->SpawnedAICharacters.Add(Result.Pawn, LocalSpawnData.CapacityWeight);

								break;
							}
						}
					}
				}
			} while (false/*++SpawnCount < SpawnCountMax*/);
		}
	}
	return false;
}

FNeonAISpawnResult ANeonAISpawnPOIActor::DealTrackableSpawnAreaes(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData)
{
	check(LocalEntryState);
	FNeonAISpawnResult Result;

	const TArray<TObjectPtr<ANeonAISpawnArea>>& LocalSpawnAreaes =
		LocalActorData.SpawnInAreaes.IsEmpty() ? (LocalEntryState->CurrentSpawnAreaes.IsEmpty() ? this->CurrentSpawnAreaes : LocalEntryState->CurrentSpawnAreaes) : LocalActorData.CurrentSpawnAreaes;

	if (!LocalSpawnAreaes.IsEmpty())
	{
		UWorld* World = GetWorld();
		verifyf(World, TEXT("[lvzx] ANeonAISpawnPOIActor.DealTrackableSpawnAreaes: World is null pointer!"));
		if (World)
		{
			/*UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(World);
			if (NavSystem)//在区域计算了
			{*/
				int32 RandomAreaIndex = FMath::RandHelper(LocalSpawnAreaes.Num());
				ANeonAISpawnArea* SpawnVolume = LocalSpawnAreaes[RandomAreaIndex];
				if (SpawnVolume)
				{
					if (INeonAISpawnableInterface::Execute_IsActive(SpawnVolume))
					{
						FVector OutValidPoints = SpawnVolume->GetActorLocation();

						FNavAgentProperties AgentProperties = FNavAgentProperties::DefaultProperties;
						if (AISpawnSubsystem)
						{
							if (LocalActorData.SpawnDataTag.IsValid())
							{
								AgentProperties = AISpawnSubsystem->GetNavAgentPropertiesRefBySpawnTag(LocalActorData.SpawnDataTag);
							}
							else if (LocalActorData.PawnClass)
							{
								AgentProperties = AISpawnSubsystem->GetNavAgentPropertiesRefByPawnClass(LocalActorData.PawnClass.Get());
							}
						}

						FRotator Rotation(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f);
						FTransform RandomTransform(Rotation, OutValidPoints);
						if (SpawnVolume->GetAreaValidRandomPoints(OutValidPoints, AgentProperties))
						{
							//导航检测成功用里面的值，否则用外面就是盒子本身的最大边界位置随机
						}
						RandomTransform.SetLocation(OutValidPoints);
						Result = SpawnAIActor(LocalEntryState, LocalActorData, RandomTransform, SpawnVolume);
					}
				}
			/*}*/ 
		}
	}
	return Result;
}

FNeonAISpawnResult ANeonAISpawnPOIActor::DealTrackableSpawnPoints(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData)
{
	check(LocalEntryState);
	FNeonAISpawnResult Result;
	
	const TArray<TObjectPtr<ANeonAISpawnPoint>>& LocalSpawnPoints =
		LocalActorData.SpawnInPoints.IsEmpty() ? (LocalEntryState->CurrentSpawnPoints.IsEmpty() ? this->CurrentSpawnPoints : LocalEntryState->CurrentSpawnPoints) : LocalActorData.CurrentSpawnPoints;

	int32 PointsLength = LocalSpawnPoints.Num();
	if (PointsLength)
	{
		int32 RandomPointIndex = FMath::RandHelper(PointsLength);

		ANeonAISpawnPoint* SpawnPoint = LocalSpawnPoints[RandomPointIndex];
		if (SpawnPoint)
		{
			if (INeonAISpawnableInterface::Execute_IsActive(SpawnPoint))
			{
				FTransform RandomTransform = SpawnPoint->GetTransform();
				//const FAIActorData& LocalActorData = LocalSpawnData.ActorData;
				FNavAgentProperties AgentProperties = FNavAgentProperties::DefaultProperties;
				if (AISpawnSubsystem)
				{
					if (LocalActorData.SpawnDataTag.IsValid())
					{
						AgentProperties = AISpawnSubsystem->GetNavAgentPropertiesRefBySpawnTag(LocalActorData.SpawnDataTag);
					}
					else if (LocalActorData.PawnClass)
					{
						AgentProperties = AISpawnSubsystem->GetNavAgentPropertiesRefByPawnClass(LocalActorData.PawnClass.Get());
					}
				}
				RandomTransform.SetLocation(SpawnPoint->GetSpawnRandomLocationOffset(AgentProperties));
				RandomTransform.SetRotation(FQuat(SpawnPoint->GetSpawnRandomDeflection()));
				Result = SpawnAIActor(LocalEntryState, LocalActorData, RandomTransform, SpawnPoint);
			}
		}
	}
	return Result;
}

FNeonAISpawnResult ANeonAISpawnPOIActor::DealTrackableSpawnNearThePlayer(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData)
{
	check(LocalEntryState);
	FNeonAISpawnResult Result;

	UWorld* World = GetWorld();
	verifyf(World, TEXT("[lvzx] ANeonAISpawnPOIActor.DealTrackableSpawnNearThePlayer: World is null pointer!"));
	if (World)
	{
		UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(World);;
		for (auto It = World->GetPlayerControllerIterator(); It; It++)
		{
			APlayerController* LocalPC = It->Get();

			ACharacter* LocalPawn = LocalPC ? Cast<ACharacter>(LocalPC->GetPawn()) : nullptr;
			if (LocalPawn)
			{
				FVector VolumeCenter = LocalPawn->GetActorLocation();
				FVector VolumeExtent = this->GetActorLocation() - VolumeCenter;

				float PawnFromPOISize = VolumeExtent.Size();
				if (PawnFromPOISize > LocalEntryState->SpawnEntry.InPOIActorRange/*CapacityRange*/)
				{
					continue;
				}
				//FVector PlayerNewExtent;
				//PlayerNewExtent.X = LocalEntryState.
					//CapacityRange
				FNavLocation NavLocation;
				if (NavSystem->GetRandomPointInNavigableRadius(VolumeCenter, LocalEntryState->SpawnEntry.MaxDistanceToPlayer - LocalEntryState->SpawnEntry.MinDistanceToPlayer, NavLocation))
				{
					NavLocation.Location.X += LocalEntryState->SpawnEntry.MinDistanceToPlayer;
					NavLocation.Location.Y += LocalEntryState->SpawnEntry.MinDistanceToPlayer;
					// 将 FNavLocation 转换为 FTransform
					const FTransform& RandomTransform = GetRandomTransformFromNavLocation(NavLocation);
					// 在 NavMesh 上生成怪物
					Result = SpawnAIActor(LocalEntryState, LocalActorData, RandomTransform);
				}
			}
		}
	}
	return Result;
}

FNeonAISpawnResult ANeonAISpawnPOIActor::DealTrackableSpawnTroop(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData)
{
	check(LocalEntryState);
	FNeonAISpawnResult Result;

	const TArray<TObjectPtr<ANeonAISpawnTroop>>& LocalSpawnTroops =
		LocalActorData.SpawnInTroops.IsEmpty() ? (LocalEntryState->CurrentSpawnTroops.IsEmpty() ? this->CurrentSpawnTroops : LocalEntryState->CurrentSpawnTroops) : LocalActorData.CurrentSpawnTroops;

	if (!LocalSpawnTroops.IsEmpty())
	{
		int32 RandomTroopIndex = FMath::RandHelper(LocalSpawnTroops.Num());
		ANeonAISpawnTroop* SpawnTroop = LocalSpawnTroops[RandomTroopIndex];
		if (SpawnTroop)
		{
			if (INeonAISpawnableInterface::Execute_IsActive(SpawnTroop))
			{
				FTransform FirstTransform = SpawnTroop->GetPathLocation(0);
				FVector RandomOffset = FirstTransform.GetLocation() + SpawnTroop->GetRandomOffsetLocation();
				FirstTransform.SetLocation(RandomOffset);
				Result = SpawnAIActor(LocalEntryState, LocalActorData, FirstTransform, SpawnTroop);
				if (Result.SpawnSuccess && Result.Pawn)
				{
					//Result.Pawn->SetOwner(SpawnTroop);
					//SpawnTroop->GetAllChildActors();
					ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Result.Pawn);
					if (AICharacter)
					{
						//SpawnTroop->AddAICharacter(Result.Pawn); //2025.5.8 改为组件挂在POI信息
						AICharacter->OnCharacterDeath.AddUniqueDynamic(SpawnTroop, &ANeonAISpawnTroop::OnSpawnedAIDead);
					}
				}
			}
		}
	}

	return Result;
}

void ANeonAISpawnPOIActor::DealTrackableRequestSupport(UNeonAISpawnEntryState* LocalEntryState)
{
	check(LocalEntryState);

	//if (LocalEntryState->RequestSupportEntryState)
	if (LocalEntryState->RequestSupportPawn)
	{
		return;
	}
	UWorld* World = GetWorld();
	verifyf(World, TEXT("[lvzx] ANeonAISpawnPOIActor.DealTrackableSpawnNearThePlayer: World is null pointer!"));
	if (World)
	{
		ANeonAICharacter* FarestAICharacther = nullptr;
		float FarestFormPlayerMin = LocalEntryState->SpawnEntry.FarFormPlayerRangeMin;
		float FarestFormPlayerMax = LocalEntryState->SpawnEntry.FarFormPlayerRangeMax;

		TArray<AActor*> OutActors;
		UGameplayStatics::GetAllActorsOfClass(World, LocalEntryState->SpawnEntry.RequestSupportPawnClass, OutActors);


		TArray<AActor*> AllPlayerPawnActors;
		for (auto It = World->GetPlayerControllerIterator(); It; It++)
		{
			APlayerController* LocalPC = It->Get();
			ACharacter* LocalPawn = LocalPC ? Cast<ACharacter>(LocalPC->GetPawn()) : nullptr;
			if (LocalPawn)
			{
				AllPlayerPawnActors.Add(LocalPawn);

			}
		}
		const FVector& LocalAllPlayerCenter = UGameplayStatics::GetActorArrayAverageLocation(AllPlayerPawnActors);

	
		for (AActor* LocalActor : OutActors)
		{
			ANeonAICharacter* LocalAICharacther = Cast<ANeonAICharacter>(LocalActor);
			if (!LocalAICharacther || !LocalAICharacther->GetController())
			{
				continue;
			}
			//距离多远外并且没有断肢，而且在视野中(有攻击目标)
			const ENeonAILimbInjuredFlags LocalInjuredFlags = LocalAICharacther->GetInjuredFlags();
			const int32 LocalFlagCount = UNeonAIBlueprintLibrary::GetLimbInjuredFlagCount(LocalInjuredFlags);
			if (LocalFlagCount == 0)
			{
				const FVector& LocalFarFormPlayerVector = LocalAICharacther->GetActorLocation() - LocalAllPlayerCenter;
				float FarFormPlayer = LocalFarFormPlayerVector.Size();
				if (FarFormPlayer >= FarestFormPlayerMin && FarFormPlayer <= FarestFormPlayerMax)
				{
					UBlackboardComponent* LocalBlackboardComponent = LocalAICharacther->GetController()->GetComponentByClass<UBlackboardComponent>();
					if (LocalBlackboardComponent)
					{
						static const FName TargetActor("TargetActor");//攻击目标黑板名字

						UObject* TargetActorObject = LocalBlackboardComponent->GetValueAsObject(TargetActor);
						if (TargetActorObject)
						{
							FarestFormPlayerMin = FarFormPlayer;
							FarestAICharacther = LocalAICharacther;

							static const FName RequestSupportEntryState("RequestSupportEntryState");//攻击目标黑板名字

							LocalBlackboardComponent->SetValueAsObject(RequestSupportEntryState, LocalEntryState);

							//LocalEntryState->RequestSupportPawn = LocalAICharacther;
							break;
						}
					}
				}
			}
		}

		//if(false && FarestAICharacther)
		//{
		//	//调用ga准备播放召唤动画
		//	ULyraAbilitySystemComponent* LocalAbilitySystemComponent = Cast<ULyraAbilitySystemComponent>(FarestAICharacther->GetAbilitySystemComponent());
		//	if (LocalAbilitySystemComponent)
		//	{
		//		FGameplayTagContainer		LocalRequestSupportAbility(FGameplayTag::RequestGameplayTag(FName("Ability.AI.RequestSupport")));
		//		ULyraGameplayAbility* OutLyraGameplayAbility;
		//		if (LocalAbilitySystemComponent->ActivateAbilityByTags(LocalRequestSupportAbility, OutLyraGameplayAbility))
		//		{
		//			if (OutLyraGameplayAbility && OutLyraGameplayAbility->IsActive())
		//			{
		//				//OutLyraGameplayAbility->OnAbilityEnded.AddUniqueDynamic(this, );
		//			}
		//		}
		//	}
		//}
	}

}

FNeonAISpawnResult ANeonAISpawnPOIActor::DealTrackableRequestSupport(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData)
{
	check(LocalEntryState);

	FNeonAISpawnResult Result;

	if (LocalEntryState->RequestSupportPawn)
	{
		UWorld* World = GetWorld();
		verifyf(World, TEXT("[lvzx] ANeonAISpawnPOIActor.DealTrackableSpawnNearThePlayer: World is null pointer!"));
		if (World)
		{
			UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(World);
			AActor* LocalAIActor = LocalEntryState->RequestSupportPawn;
			check(LocalAIActor)
			const FVector& VolumeCenter = LocalAIActor->GetActorLocation();
			FNavLocation NavLocation;
			if (NavSystem->GetRandomPointInNavigableRadius(VolumeCenter, LocalEntryState->SpawnEntry.SpawnRange, NavLocation))
			{
				//NavLocation.Location.X += LocalEntryState->SpawnEntry.MinDistanceToPlayer;
				//NavLocation.Location.Y += LocalEntryState->SpawnEntry.MinDistanceToPlayer;
				// 将 FNavLocation 转换为 FTransform
				const FTransform& RandomTransform = GetRandomTransformFromNavLocation(NavLocation);
				// 在 NavMesh 上生成怪物

				//FEnemySpawnData LocalActorData;
				//LocalActorData.SpawnDataTag = LocalEntryState->SpawnEntry.RequestSupportSpawnTag;
				Result = SpawnAIActor(LocalEntryState, LocalActorData, RandomTransform);
				if (Result.SpawnSuccess && Result.Pawn)
				{
					LocalEntryState->RequestSupportPawn = nullptr;
				}
			}
		}
	}
	return Result;
}

void ANeonAISpawnPOIActor::OnCallDealTrackableRequestSupport(UNeonAIPOIActorComponent* POIActorComponent)
{
	check(POIActorComponent); //不可能为空的
	FNeonAISpawnResult Result;
	//auto LocalEntryState = POIActorComponent->EntryState;
	//if (LocalEntryState)
	//{
		//LocalEntryState->bCanRequestSupper = true;
		ANeonAICharacter* LocalAICharacther = Cast<ANeonAICharacter>(POIActorComponent->GetOwner());
		if (LocalAICharacther && LocalAICharacther->GetController())
		{
			UBlackboardComponent* LocalBlackboardComponent = LocalAICharacther->GetController()->GetComponentByClass<UBlackboardComponent>();
			if (LocalBlackboardComponent)
			{
				static const FName RequestSupportEntryState("RequestSupportEntryState");//攻击目标黑板名字

				UNeonAISpawnEntryState* LocalEntryState = Cast<UNeonAISpawnEntryState>(LocalBlackboardComponent->GetValueAsObject(RequestSupportEntryState));

				if (LocalEntryState)
				{
					//LocalEntryState->bCanRequestSupportFinish = true;
					LocalEntryState->RequestSupportPawn = LocalAICharacther;
					//LocalEntryState->RequestSupportEntryState = POIActorComponent->EntryState;
				}
			}
		}
	//}
}

FNeonAISpawnResult ANeonAISpawnPOIActor::DealTrackableSpawnNest(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData)
{
	check(LocalEntryState);
	FNeonAISpawnResult Result;

	LocalEntryState->NestSpawnStateCheck();

	const TArray<TObjectPtr<ANeonAISpawnPoint>>& LocalSpawnPoints = LocalActorData.CurrentSpawnPoints;
		//LocalActorData.SpawnInPoints.IsEmpty() ? (LocalEntryState->SpawnPoints.IsEmpty() ? this->CurrentSpawnPoints : LocalEntryState->SpawnPoints) : LocalActorData.SpawnInPoints.Array();

	int32 LocalNestSpawnCount = FMath::Min(LocalActorData.NestSpawnCountNow, LocalSpawnPoints.Num());
	if (LocalNestSpawnCount)
	{
		UWorld* World = GetWorld();
		verifyf(World, TEXT("[lvzx] ANeonAISpawnPOIActor.DealTrackableSpawnNest: World is null pointer!"));
		if (World)
		{
			int32 RandomPointIndex = FMath::RandHelper(LocalNestSpawnCount);

			ANeonAISpawnPoint* SpawnPoint = LocalSpawnPoints[RandomPointIndex];;
			if (SpawnPoint)
			{
				if (INeonAISpawnableInterface::Execute_IsActive(SpawnPoint))
				{
					FTransform RandomTransform = SpawnPoint->GetTransform();
					//const FAIActorData& LocalActorData = LocalSpawnData.ActorData;
					RandomTransform.SetLocation(SpawnPoint->GetSpawnRandomLocationOffset());
					RandomTransform.SetRotation(FQuat(SpawnPoint->GetSpawnRandomDeflection()));
					Result = SpawnAIActor(LocalEntryState, LocalActorData, RandomTransform, SpawnPoint);
				}
			}
		}
	}
	return Result;
}

FNeonAISpawnResult ANeonAISpawnPOIActor::SpawnAIActor(UNeonAISpawnEntryState* LocalEntryState, const FEnemySpawnData& LocalActorData, FTransform Transform, TScriptInterface<INeonAISpawnableInterface> Spawnable)
{
	//if (AISpawnSubsystem)
	//{
	//	return AISpawnSubsystem->SpawnAI(LocalActorData.ControllClass, LocalActorData.PawnClass, Transform);
	//}
	if (AISpawnSubsystem == nullptr)
	{
		UWorld* World = GetWorld();
		if (World)
		{
			AISpawnSubsystem = World->GetSubsystem<UNeonAISpawnSubsystem>();
		}
	}
	FNeonAISpawnResult Result;
	if (AISpawnSubsystem)
	{
		Transform.SetScale3D(FVector(1.0f));
		if (LocalActorData.SpawnDataTag.IsValid())
		{
			Result = AISpawnSubsystem->SpawnAI(LocalActorData.SpawnDataTag, Transform);
		}
		else
		{
			FNeonAISpawnParameters NeonAISpawnParameters;
			NeonAISpawnParameters.PawnClass = LocalActorData.PawnClass;
			NeonAISpawnParameters.RuntimeParameters.OverrideBehavior = LocalActorData.Behavior;
			NeonAISpawnParameters.RuntimeParameters.SpawnTransform = Transform;
			Result = AISpawnSubsystem->SpawnAI(NeonAISpawnParameters);
		}
		if (Result.SpawnSuccess && Result.Pawn)
		{
			//给POI生成的怪物增加标记
			UNeonAIPOIActorComponent* POIActorComponent = NewObject<UNeonAIPOIActorComponent>(Result.Pawn, FName("POIActorComponent"));
			checkf(POIActorComponent, TEXT("[lvzx] POIActorComponent is null pointer!"));
			if (POIActorComponent)
			{
				POIActorComponent->POIActor = this;
				POIActorComponent->EntryState = LocalEntryState;
				POIActorComponent->SpawnableActor = Spawnable;
				POIActorComponent->RegisterComponent();
			}

			const UNeonAIBehaviorSettings* DefaultSetting = UNeonAIBehaviorSettings::Get();
			if (DefaultSetting && LocalActorData.Behavior == DefaultSetting->BehaviorForceSearchTag)
			{
				ANeonAIController* ResultController = Result.Pawn->GetController<ANeonAIController>();
				if (ResultController)
				{
					ResultController->TryAddClosestPlayerCharacterToHatred(LocalActorData.ForceSearchDistance);
				}
			}
		}
	}
	return Result;
}

FTransform ANeonAISpawnPOIActor::GetRandomTransformFromNavLocation(const FNavLocation& NavLocation, FVector RandomLocation) const
{
	// 获取 NavLocation 的位置
	FVector Location = NavLocation.Location + RandomLocation;

	// 随机生成旋转（Yaw 为 0 到 360 度，Pitch 和 Roll 为 0）
	FRotator Rotation(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f);

	// 随机生成缩放（假设缩放范围为 0.5 到 2.0）
	//FVector Scale(FMath::FRandRange(0.5f, 2.0f), FMath::FRandRange(0.5f, 2.0f), FMath::FRandRange(0.5f, 2.0f));

	// 创建 FTransform
	FTransform Transform(Rotation, Location/*, Scale*/);

	return Transform;
}