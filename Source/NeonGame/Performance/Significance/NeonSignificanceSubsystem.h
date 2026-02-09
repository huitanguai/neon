#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "ConvexVolume.h"
#include "NeonSignificanceSubsystem.generated.h"

class ANeonAICharacter;

USTRUCT()
struct FNeonAISignificanceVisibilityData
{
	GENERATED_BODY()

	FNeonAISignificanceVisibilityData()
	{
		IsInPlayerFrustum = false;
	}

	void ResetCurrentVisibilityInfo()
	{
		ClosestDistance = FLT_MAX;
		ClosestPlayerController.Reset();
		IsInPlayerFrustum = false;
	}
	
	TWeakObjectPtr<APlayerController> ClosestPlayerController;
	float ClosestDistance = FLT_MAX;
	double LastInPlayerFrustumTime = -1.f;
	uint8 IsInPlayerFrustum : 1;
};

USTRUCT()
struct FNeonPlayerSignificanceData
{
	GENERATED_BODY()
	
	FConvexVolume Frustum;
	
	FTransform Transform;
};

UCLASS(config = NeonSignificance, defaultconfig, DisplayName = "NeoSignificanceSubsystem")
class UNeonSignificanceSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

	UNeonSignificanceSubsystem();

public:
	virtual TStatId GetStatId() const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	
	void Tick_ActorVisibility(float DeltaTime);

	UFUNCTION()
	void OnPawnBeginPlay(APawn* Pawn);

	UFUNCTION()
	void OnActorSpawned(AActor* Actor);

	bool WasActorInPlayerFrustum(AActor* Actor, const float TimeWindow) const;

	const FNeonAISignificanceVisibilityData* GetActorVisibilityData(AActor* Actor) const;

	UPROPERTY(Config)
	float PlayerFrustumTickInterval = 0.1f;

	// UPROPERTY(Config)
	// float ConsiderFrustumDistance = 10000.f;
protected:
	FDelegateHandle PawnBeginPlayDelegateHandle;
	FDelegateHandle ActorSpawnedDelegateHandle;

private:
	float NextFrustumTickTime = 0.f;
	TMap<TObjectKey<APlayerController>, FNeonPlayerSignificanceData> PlayerSignificanceDataMap;
	TMap<TObjectKey<AActor>, FNeonAISignificanceVisibilityData> ActorVisibilityDataMap;
	uint32 LastVisibilityNum = 0;
};
