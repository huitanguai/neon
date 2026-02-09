// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Spawn/NeonAISpawnPoint.h"
#include "AI/Spawn/POI/NeonAISpawnPOIActor.h"
#include "AI/Spawn/POI/NeonAIProcessPOIActor.h"
#include "AI/Navigation/NeonRecastNavMesh.h"
#include "Components/ArrowComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BillboardComponent.h"
#include "DrawDebugHelpers.h"
#include "NeonAISpawnFeedComponent.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavigationSystem.h"
#include "NavFilters/NavigationQueryFilter.h"

// Sets default values
ANeonAISpawnPoint::ANeonAISpawnPoint()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	GetCapsuleComponent()->InitCapsuleSize(50.0f, 65.0f);
	GetCapsuleComponent()->SetShouldUpdatePhysicsVolume(false);


	//SpawnFeedComponent = CreateDefaultSubobject<UNeonAISpawnFeedComponent>(TEXT("AISpawnFeed"));
	//if (SpawnFeedComponent)
	//{
	//	SpawnFeedComponent->OnKeepFeedingChangeEvent.AddDynamic(this, &ANeonAISpawnPoint::OnKeepFeedingChangeEvent);
	//}

#if WITH_EDITORONLY_DATA
	ArrowComponent = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));

	if (!IsRunningCommandlet())
	{
		if (GetGoodSprite())
		{
			GetGoodSprite()->SetVisibility(true);
			GetGoodSprite()->SetRelativeScale3D(FVector(1.0f));
		}
		if (GetBadSprite())
		{
			GetBadSprite()->SetVisibility(false);
			GetBadSprite()->SetRelativeScale3D(FVector(1.0f));
		}

		if (ArrowComponent)
		{
			ArrowComponent->ArrowColor = FColor(150, 200, 255);

			ArrowComponent->ArrowSize = 1.0f;
			ArrowComponent->bTreatAsASprite = true;
			ArrowComponent->SetupAttachment(GetCapsuleComponent());
			ArrowComponent->bIsScreenSizeScaled = true;
		}
	}

	bIsSpatiallyLoaded = false;
#endif // WITH_EDITORONLY_DATA
}

// Called when the game starts or when spawned
void ANeonAISpawnPoint::BeginPlay()
{
	Super::BeginPlay();
	
	if (HasAuthority())
	{
	}
}

// Called every frame
//void ANeonAISpawnPoint::Tick(float DeltaTime)
//{
//	Super::Tick(DeltaTime);
//}

FRotator ANeonAISpawnPoint::GetSpawnRandomDeflection()
{
	//simulated
	FRotator LocalRotation = this->GetActorRotation();

	if (RandomDeflectionValues > 0)
	{
		LocalRotation.Pitch = FMath::SRand() * RandomDeflectionValues - RandomDeflectionValues / 2;
	}
	return LocalRotation;
}

FVector ANeonAISpawnPoint::GetSpawnRandomLocationOffset(const FNavAgentProperties& AgentProperties)
{
	FVector LocalLocation = this->GetActorLocation();

	//if (RandomLocationOffsets > 0)
	//{
	//	LocalLocation.X += FMath::RandRange(-RandomLocationOffsets, RandomLocationOffsets);
	//	LocalLocation.Y += FMath::RandRange(-RandomLocationOffsets, RandomLocationOffsets);
	//}
	UNavigationSystemV1* NavSystemV1 = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!NavSystemV1)
	{
		return LocalLocation;
	}
	ANavigationData* NavData = nullptr;
	if (AgentProperties == FNavAgentProperties::DefaultProperties)
	{
		//NavData = NavSystemV1->GetMainNavData();
		NavData = NavSystemV1->GetDefaultNavDataInstance();
	}
	else
	{
		NavData = NavSystemV1->GetNavDataForProps(AgentProperties);
	}
	if (NavData)
	{
		float LocalRadius = RandomLocationOffsets;
		if (LocalRadius < 1)
		{
			LocalRadius = 1;
		}
		FNavLocation NavLocation;
		bool bSuccess = false;
		// NOTE: 使用基于 poly 的 Region 过滤，避免“先投射后过滤”导致主导航面遗漏。
		if (bFilterByMainRegion)
		{
			const ANeonRecastNavMesh* NeonNavMesh = Cast<ANeonRecastNavMesh>(NavData);
			if (NeonNavMesh)
			{
				bSuccess = NeonNavMesh->GetRandomReachablePointInRadiusWithRegionFilter(
					LocalLocation, LocalRadius, NavLocation, nullptr, nullptr, bFilterByMainRegion, bAllowTempRegion);
			}
		}
		if (!bSuccess)
		{
			// NOTE: Region 过滤失败时，是否回退到引擎原生选点逻辑由配置控制。
			if (!bFilterByMainRegion || bFallbackToDefaultNavigationQuery)
			{
				bSuccess = NavData->GetRandomReachablePointInRadius(LocalLocation, LocalRadius, NavLocation);
			}
		}
		if (bSuccess)
		{
			LocalLocation = NavLocation.Location;
		}
	}
	return LocalLocation;
}

FVector ANeonAISpawnPoint::K2_GetSpawnRandomLocationOffset(const FNavAgentProperties& AgentProperties)
{
	return GetSpawnRandomLocationOffset(AgentProperties);
}

//void ANeonAISpawnPoint::OnKeepFeedingChangeEvent(AActor* ThisOwner, bool bNowKeepFeeding)
//{
//}

//+++ 通过 INeonAISpawnableInterface 继承

bool ANeonAISpawnPoint::IsActive_Implementation()
{
	return this->bIsActive;
}

void ANeonAISpawnPoint::SetActive_Implementation(bool bActive)
{
	this->bIsActive = bActive;
}

bool ANeonAISpawnPoint::K2_IsActive()
{
	return IsActive_Implementation();
}

//--- 通过 INeonAISpawnableInterface 继承

//+++ 通过 INeonAISpawnFeedInterface 继承

UNeonAISpawnFeedComponent* ANeonAISpawnPoint::GetNeonAISpawnFeedComponent() const
{
	return FindComponentByClass<UNeonAISpawnFeedComponent>();
}

//--- 通过 INeonAISpawnFeedInterface 继承

#if WITH_EDITORONLY_DATA
UArrowComponent* ANeonAISpawnPoint::GetArrowComponent() const { return ArrowComponent; }
#endif


#if WITH_EDITOR

void ANeonAISpawnPoint::CheckAssets()
{
	//ReferencedSpawnEntres.Empty();
	//ReferencedSpawnEntres2.Add(NewObject<UNeonAISpawnEntryTest>(this));
	//ReferencedSpawnEntres3.Add(NewObject<UMyObject>(this));	this->Tags.Empty();

	if (_PrevSpawnableTag.IsValid() && _PrevSpawnableTag != SpawnableTag)
	{
		this->Tags.Remove(_PrevSpawnableTag.GetTagName());
	}
	if (SpawnableTag.IsValid())
	{
		this->Tags.AddUnique(SpawnableTag.GetTagName());
	}
	_PrevSpawnableTag = SpawnableTag;

	for (auto It = this->ReferencedPOIActors.CreateIterator(); It ; ++It)
	{
		ANeonAIBasePOIActor* BasePOIActor = (*It).Get();
		ANeonAISpawnPOIActor* POIActor = Cast<ANeonAISpawnPOIActor>(BasePOIActor);
		if (POIActor)
		{
			bool bHasReferenced = false;
			for (const TPair<FName, FNeonAISpawnEntry>& LocalEntryPair : POIActor->SpawnEntryMap)
			{
				const FNeonAISpawnEntry& LocalSubEntry = LocalEntryPair.Value;
				if (LocalSubEntry.SpawnInPoints.Find(this) != nullptr)
				{
					bHasReferenced = true;
					break;
				}
				for (const FEnemySpawnData& LocalSpawnData : LocalSubEntry.EnemySpawnDatas)
				{
					if (LocalSpawnData.SpawnInPoints.Find(this) != nullptr)
					{
						bHasReferenced = true;
						break;
					}
				}
				if (bHasReferenced)
				{
					break;
				}
			}
			if (!bHasReferenced && POIActor->SpawnInPoints.Find(this) != nullptr)
			{
				bHasReferenced = true;
			}
			if (!bHasReferenced)
			{
				It.RemoveCurrent();
			}
		}
		else
		{
			It.RemoveCurrent();
		}
	}

	if (UWorld* World = GetWorld())
	{
		TArray<TObjectPtr<ANeonAIProcessPOIActor>> LocalAllProcessPOIActors;
		ANeonAIProcessPOIActor::GetAllActorsOfClass<TArray>(World, LocalAllProcessPOIActors, false, true);
		//ANeonAIProcessPOIActor::GetAllActorsOfClassWithTag<TArray, ANeonAIProcessPOIActor>(World, FName(), LocalAllProcessPOIActors, true);

		for (ANeonAIProcessPOIActor* ProcessPOIActor : LocalAllProcessPOIActors)
		{
			if (ProcessPOIActor)
			{
				ProcessPOIActor->CheckAssets();
				if (ProcessPOIActor->AllReferenceSpawnableTags.HasTagExact(this->SpawnableTag))
				{
					this->ReferencedPOIActors.Add(ProcessPOIActor);
				}
				else
				{
					this->ReferencedPOIActors.Remove(ProcessPOIActor);
				}
			}
		}
	}
}

void ANeonAISpawnPoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	DrawReferenceActorsDebugLine();
}

void ANeonAISpawnPoint::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	CheckAssets();
	DrawReferenceActorsDebugLine();
}

void ANeonAISpawnPoint::PushSelectionToProxies()
{
	Super::PushSelectionToProxies();
	CheckAssets();
	DrawReferenceActorsDebugLine();
}

void ANeonAISpawnPoint::DrawReferenceActorsDebugLine()
{
	if (!IsSelectedInEditor())
	{
		FlushPersistentDebugLines(GetWorld());
		return;
	}
	ANeonAISpawnPOIActor::DrawReferenceSpawnPointLines<TSet>(this, this->ReferencedPOIActors);
}

#endif //WITH_EDITOR
