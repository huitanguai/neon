#include "NeonSignificanceSubsystem.h"

#include "NeonSignificanceComponent.h"
#include "SignificanceManager.h"
#include "NeonSignificanceManager.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/Character/NeonAICharacter.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

UNeonSignificanceSubsystem::UNeonSignificanceSubsystem()
{
	
}

TStatId UNeonSignificanceSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNeonSignificanceSubsystem, STATGROUP_Tickables);
	
}

void UNeonSignificanceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UNeonSignificanceSubsystem::Deinitialize()
{
	Super::Deinitialize();
	APawn::OnPawnBeginPlay.Remove(PawnBeginPlayDelegateHandle);
	if (UWorld* World = GetWorld())
	{
		World->RemoveOnActorSpawnedHandler(ActorSpawnedDelegateHandle);
	}
	PlayerSignificanceDataMap.Reset();
	ActorVisibilityDataMap.Reset();
}

void UNeonSignificanceSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	const FOnActorSpawned::FDelegate ActorSpawnedDelegate = FOnActorSpawned::FDelegate::CreateUObject(this, &UNeonSignificanceSubsystem::OnActorSpawned);
	ActorSpawnedDelegateHandle = InWorld.AddOnActorSpawnedHandler(ActorSpawnedDelegate);
	PawnBeginPlayDelegateHandle = APawn::OnPawnBeginPlay.AddUObject(this, &UNeonSignificanceSubsystem::OnPawnBeginPlay);
}

void UNeonSignificanceSubsystem::OnPawnBeginPlay(APawn* Pawn)
{
	if (IsValid(Pawn) && Pawn->FindComponentByClass<UNeonSignificanceComponent>() != nullptr)
	{
		ActorVisibilityDataMap.FindOrAdd(Pawn);
	}
}

void UNeonSignificanceSubsystem::OnActorSpawned(AActor* Actor)
{
}

void UNeonSignificanceSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	NextFrustumTickTime -= DeltaTime;
	if (NextFrustumTickTime > 0.f)
	{
		return;
	}

	NextFrustumTickTime = PlayerFrustumTickInterval;
	PlayerSignificanceDataMap.Reset();

	UNeonSignificanceManager* SignificanceManager = Cast<UNeonSignificanceManager>(USignificanceManager::Get(GetWorld()));
	if (SignificanceManager == nullptr)
	{
		return;
	}
	
	TArray<FTransform> TransformArray;
	const int PlayerNums = UGameplayStatics::GetNumPlayerControllers(GetWorld());
	for (int i = 0; i < PlayerNums; i++)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), i))
		{
			FVector ViewLocation = FVector::ZeroVector;
			FRotator ViewRotation = FRotator::ZeroRotator;
			PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
			FTransform PCTransform(ViewRotation, ViewLocation);
			
			TransformArray.Add(PCTransform);
			auto& SignificanceData = PlayerSignificanceDataMap.FindOrAdd(PC);
			SignificanceData.Frustum = UNeonAIBlueprintLibrary::CreateFrustumVolumeForActor(PC);
			SignificanceData.Transform = PCTransform;
		}
	}
	Tick_ActorVisibility(PlayerFrustumTickInterval);
	SignificanceManager->Update(TArrayView<FTransform>(TransformArray));
}

void UNeonSignificanceSubsystem::Tick_ActorVisibility(float DeltaTime)
{
	for (auto It = ActorVisibilityDataMap.CreateIterator(); It; ++It)
	{
		AActor* Actor = It.Key().ResolveObjectPtr();
		if (IsValid(Actor))
		{
			FNeonAISignificanceVisibilityData& VisibilityData = It.Value();
			const FVector ActorLocation = Actor->GetActorLocation();
			VisibilityData.ResetCurrentVisibilityInfo();

			// Skip if actor is a NeonAICharacter with MassLOD
			// if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(Actor))
			// {
			// 	if (AICharacter->HasMassLOD())
			// 	{
			// 		continue;
			// 	}
			// }

			for (auto PlayerFrustumIt = PlayerSignificanceDataMap.CreateIterator(); PlayerFrustumIt; ++PlayerFrustumIt)
			{
				if (!VisibilityData.IsInPlayerFrustum)
				{
					const FConvexVolume& FrustumVolume = PlayerFrustumIt.Value().Frustum;
					if (FrustumVolume.IntersectPoint(ActorLocation))
					{
						VisibilityData.IsInPlayerFrustum = true;
						VisibilityData.LastInPlayerFrustumTime = GetWorld()->GetTimeSeconds();
						VisibilityData.ClosestPlayerController = PlayerFrustumIt.Key().ResolveObjectPtr();
						VisibilityData.ClosestDistance = FVector::Distance(ActorLocation, PlayerFrustumIt.Value().Transform.GetLocation());
					}
				}
				else
				{
					const FVector PlayerLocation = PlayerFrustumIt.Value().Transform.GetLocation();
					const float Distance = FVector::Distance(ActorLocation, PlayerLocation);
					if (VisibilityData.ClosestDistance < Distance)
					{
						VisibilityData.ClosestPlayerController = PlayerFrustumIt.Key().ResolveObjectPtr();
						VisibilityData.ClosestDistance = Distance;
					}
				}
			}
		}
		else
		{
			It.RemoveCurrent();
		}
	}
}

bool UNeonSignificanceSubsystem::WasActorInPlayerFrustum(AActor* Actor, const float TimeWindow) const
{
	if (IsValid(Actor) && ActorVisibilityDataMap.Contains(Actor))
	{
		const FNeonAISignificanceVisibilityData& VisibilityData = ActorVisibilityDataMap[Actor];
		if (VisibilityData.LastInPlayerFrustumTime >= 0.f)
		{
			const float CurrentTime = GetWorld()->GetTimeSeconds();
			return (CurrentTime - VisibilityData.LastInPlayerFrustumTime) < TimeWindow;
		}
	}
	return false;
}

const FNeonAISignificanceVisibilityData* UNeonSignificanceSubsystem::GetActorVisibilityData(AActor* Actor) const
{
	if (IsValid(Actor) && ActorVisibilityDataMap.Contains(Actor))
	{
		return ActorVisibilityDataMap.Find(Actor);
	}
	return nullptr;
}
