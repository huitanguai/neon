// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/Spawn/NeonAISpawnTroop.h"
#include "AI/Spawn/POI/NeonAISpawnPOIActor.h"
#include "AI/Spawn/POI/NeonAIProcessPOIActor.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavigationSystem.h"
#include "DrawDebugHelpers.h"
#include "AI/NeonAILog.h"
#include "Components/BillboardComponent.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"
#include "NeonAISpawnFeedComponent.h"
#include "Tools/NeonLogSetting.h"

// Sets default values
ANeonAISpawnTroop::ANeonAISpawnTroop(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	//bReplicates = true;

	SplineComponent = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	if (SplineComponent)
	{
		SetRootComponent(SplineComponent);

		SplineComponent->SetLocationAtSplinePoint(0, FVector(0, -100, 0), ESplineCoordinateSpace::Local, false);
		SplineComponent->SetLocationAtSplinePoint(1, FVector(0, 100, 0), ESplineCoordinateSpace::Local, true);

		SplineComponent->bSplineHasBeenEdited = true;
		SplineComponent->CreationMethod = EComponentCreationMethod::Instance;
	}


#if WITH_EDITORONLY_DATA
	SceneViewSprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));

	if (!IsRunningCommandlet())
	{
		// Structure to hold one-time initialization
		struct FConstructorStatics
		{
			ConstructorHelpers::FObjectFinderOptional<UTexture2D> NavigationTextureObject;
			FName ID_Navigation;
			FText NAME_Navigation;
			FConstructorStatics()
				: NavigationTextureObject(TEXT("/Engine/EditorResources/AI/S_NavLink"))
				, ID_Navigation(TEXT("SpawnTroop"))
				, NAME_Navigation(NSLOCTEXT("NeonAISpawnTroop", "SpawnTroop", "SpawnTroop"))
			{
			}
		};
		static FConstructorStatics ConstructorStatics;

		if (SceneViewSprite)
		{
			SceneViewSprite->Sprite = ConstructorStatics.NavigationTextureObject.Get();
			SceneViewSprite->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
			SceneViewSprite->bHiddenInGame = true;
			SceneViewSprite->SpriteInfo.Category = ConstructorStatics.ID_Navigation;
			SceneViewSprite->SpriteInfo.DisplayName = ConstructorStatics.NAME_Navigation;
			SceneViewSprite->SetupAttachment(RootComponent);
			SceneViewSprite->SetUsingAbsoluteScale(true);
			SceneViewSprite->bIsScreenSizeScaled = true;
		}
	}
#endif // WITH_EDITORONLY_DATA
}

void ANeonAISpawnTroop::PostLoad()
{
	Super::PostLoad();
}

// Called when the game starts or when spawned
void ANeonAISpawnTroop::BeginPlay()
{
	Super::BeginPlay();

	ResetTroops();
	if (HasAuthority())
	{
		//InitTroops();
	}
}

void ANeonAISpawnTroop::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReadyTimeTimerHandle);
	}
}

// Called every frame
//void ANeonAISpawnTroop::Tick(float DeltaTime)
//{
//	Super::Tick(DeltaTime);
//	if (ReadyTimeNow > 0)
//	{
//		ReadyTimeNow -= DeltaTime;
//	}
//}

void ANeonAISpawnTroop::InitTroops()
{
	for (auto It = TroopCharacters.CreateIterator(); It ; It++)
	{
		auto Enemy = *It;
		if (Enemy.IsValid())
		{
			if (!Enemy->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform))
			{
				NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("[lvzx] InitTroops %s AttachToActor to %s Failed!"), *Enemy->GetName(), *this->GetName());
			}
		}
		else
		{
			It.RemoveCurrent();
		}
	}
}

void ANeonAISpawnTroop::ResetTroops()
{
	if (HasAuthority())
	{
		ReadyTimeNow = ReadyTime;

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(ReadyTimeTimerHandle);
			World->GetTimerManager().SetTimer(ReadyTimeTimerHandle, this, &ThisClass::OnDoneTroops, ReadyTime, false);
		}
	}
}

void ANeonAISpawnTroop::OnDoneTroops()
{
	ReadyTimeNow = 0;
}

FVector ANeonAISpawnTroop::GetRandomOffsetLocation()
{
	FVector LocalRandomVector;

	LocalRandomVector.X = FMath::RandRange(RandomPointRadiusMin, RandomPointRadiusMax) * (FMath::RandBool() ? 1 : -1);
	LocalRandomVector.Y = FMath::RandRange(RandomPointRadiusMin, RandomPointRadiusMax) * (FMath::RandBool() ? 1 : -1);
	return LocalRandomVector;
}

FTransform ANeonAISpawnTroop::GetPathLocation(int32 PointIndex)
{
	if (SplineComponent)
	{
		bool bIsClosed = SplineComponent->IsClosedLoop();
		const int32 LocalSplineCount = SplineComponent->GetNumberOfSplinePoints();
		if (LocalSplineCount)
		{
			if (bIsClosed)
			{
				PointIndex = PointIndex % LocalSplineCount; //循环利用
			}
			return SplineComponent->GetTransformAtSplinePoint(PointIndex, ESplineCoordinateSpace::World);
		}
	}
	return this->GetActorTransform();
}

bool ANeonAISpawnTroop::IsEndOfThePath(int32 PointIndex) const
{
	if (SplineComponent)
	{
		bool bIsClosed = SplineComponent->IsClosedLoop();
		if (!bIsClosed)
		{
			return PointIndex >= SplineComponent->GetNumberOfSplinePoints();
		}
		return false;
	}
	return true;
}

bool ANeonAISpawnTroop::AddAICharacter(APawn* Enemy)
{
	if (Enemy)
	{
		Enemy->SetOwner(this);
		TroopCharacters.AddUnique(Enemy);
		return true;
	}
	NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("[lvzx] AddAICharacter AttachToActor to Failed!"));
	return false;
}

void ANeonAISpawnTroop::RemoveAICharacter(APawn* Enemy)
{
	if (!Enemy)
	{
		NEON_UE_LOG(this, LogNeonAISpawn, Error, TEXT("[lvzx] RemoveAICharacter AttachToActor to Failed!"));
		return;
	}
	Enemy->SetOwner(nullptr);
	TroopCharacters.Remove(Enemy);
}

bool ANeonAISpawnTroop::IsReadyTimeEnd() const
{
	return ReadyTimeNow <= 0;
}

void ANeonAISpawnTroop::OnSpawnedAIDead(ACharacter* Character)
{
	RemoveAICharacter(Character);
}

void ANeonAISpawnTroop::OnAICharacterDestroy(AActor* DestroyedActor)
{
	OnSpawnedAIDead(Cast<ACharacter>(DestroyedActor));
}

//+++ 通过 INeonAISpawnableInterface 继承

bool ANeonAISpawnTroop::IsActive_Implementation()
{
	return this->bIsActive;
}

void ANeonAISpawnTroop::SetActive_Implementation(bool bActive)
{
	if (this->bIsActive != bActive)
	{
		ResetTroops();
	}
	this->bIsActive = bActive;
}

bool ANeonAISpawnTroop::K2_IsActive()
{
	return IsActive_Implementation();
}

//--- 通过 INeonAISpawnableInterface 继承

//+++ 通过 INeonAISpawnFeedInterface 继承

UNeonAISpawnFeedComponent* ANeonAISpawnTroop::GetNeonAISpawnFeedComponent() const
{
	return FindComponentByClass<UNeonAISpawnFeedComponent>();
}

//--- 通过 INeonAISpawnFeedInterface 继承

#if WITH_EDITOR

void ANeonAISpawnTroop::CheckAssets()
{
	if (_PrevSpawnableTag.IsValid() && _PrevSpawnableTag != SpawnableTag)
	{
		this->Tags.Remove(_PrevSpawnableTag.GetTagName());
	}
	if (SpawnableTag.IsValid())
	{
		this->Tags.AddUnique(SpawnableTag.GetTagName());
	}
	_PrevSpawnableTag = SpawnableTag;

	this->CheckFix_RandomPointRadiusMinRandomPointRadiusMax();

	for (auto It = this->ReferencedPOIActors.CreateIterator(); It; ++It)
	{
		ANeonAISpawnPOIActor* POIActor = Cast<ANeonAISpawnPOIActor>((*It).Get());
		if (POIActor)
		{
			bool bHasReferenced = false;
			for (const TPair<FName, FNeonAISpawnEntry>& LocalEntryPair : POIActor->SpawnEntryMap)
			{
				const FNeonAISpawnEntry& LocalSubEntry = LocalEntryPair.Value;
				if (LocalSubEntry.SpawnInTroops.Find(this) != nullptr)
				{
					bHasReferenced = true;
					break;
				}
				for (const FEnemySpawnData& LocalSpawnData : LocalSubEntry.EnemySpawnDatas)
				{
					if (LocalSpawnData.SpawnInTroops.Find(this) != nullptr)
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
			if (!bHasReferenced && POIActor->SpawnInTroops.Find(this) != nullptr)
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

void ANeonAISpawnTroop::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	DrawReferenceActorsDebugLine();
}

void ANeonAISpawnTroop::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	CheckAssets();
	DrawReferenceActorsDebugLine();
}

void ANeonAISpawnTroop::PushSelectionToProxies()
{
	Super::PushSelectionToProxies();
	CheckAssets();
	DrawReferenceActorsDebugLine();
}

void ANeonAISpawnTroop::DrawReferenceActorsDebugLine()
{
	if (!IsSelectedInEditor())
	{
		FlushPersistentDebugLines(GetWorld());
		return;
	}
	ANeonAIBasePOIActor::DrawReferenceSpawnTroopLines<TSet>(this, this->ReferencedPOIActors);
}

#endif //WITH_EDITOR