#include "AI/Environment/NeonAIEnvironmentInfluenceArea.h"

#include "Components/BoxComponent.h"
#include "AI/Environment/NeonAIEnvironmentSubsystem.h"

ANeonAIEnvironmentInfluenceArea::ANeonAIEnvironmentInfluenceArea()
{
	PrimaryActorTick.bCanEverTick = false;

	BoundsComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("BoundsComponent"));
	RootComponent = BoundsComponent;
	BoundsComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoundsComponent->SetGenerateOverlapEvents(false);
	BoundsComponent->SetBoxExtent(FVector(1000.f, 1000.f, 500.f));
}

void ANeonAIEnvironmentInfluenceArea::BeginPlay()
{
	Super::BeginPlay();
	RegisterToSubsystem();
}

void ANeonAIEnvironmentInfluenceArea::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnregisterFromSubsystem();
	Super::EndPlay(EndPlayReason);
}

#if WITH_EDITOR
void ANeonAIEnvironmentInfluenceArea::PostEditMove(bool bFinished)
{
	Super::PostEditMove(bFinished);
	NotifyBoundsChanged();
}

void ANeonAIEnvironmentInfluenceArea::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	NotifyBoundsChanged();
}
#endif

bool ANeonAIEnvironmentInfluenceArea::GetProbabilityOverride(const FGameplayTag& EnvironmentTag, ENeonAISpawnType SpawnType, float& OutProbability, bool& bOutForceOverride) const
{
	for (const FNeonAIEnvironmentAreaOverride& Override : EnvironmentOverrides)
	{
		if (!Override.EnvironmentTag.IsValid())
		{
			continue;
		}

		if (Override.EnvironmentTag == EnvironmentTag)
		{
			if (const float* SpawnTypeProbability = Override.SpawnTypeOverrides.Find(SpawnType))
			{
				OutProbability = *SpawnTypeProbability;
			}
			else
			{
				OutProbability = Override.DefaultProbability;
			}
			bOutForceOverride = Override.bForceOverride;
			return true;
		}
	}
	return false;
}

bool ANeonAIEnvironmentInfluenceArea::ContainsLocation2D(const FVector& Location) const
{
	if (!BoundsComponent)
	{
		return false;
	}

	const FBox Bounds = BoundsComponent->Bounds.GetBox();
	return Bounds.IsInsideXY(Location);
}

FBox ANeonAIEnvironmentInfluenceArea::GetWorldBounds() const
{
	return BoundsComponent ? BoundsComponent->Bounds.GetBox() : FBox(EForceInit::ForceInitToZero);
}

void ANeonAIEnvironmentInfluenceArea::RegisterToSubsystem()
{
	if (!bEnabled)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UNeonAIEnvironmentSubsystem* Subsystem = World->GetSubsystem<UNeonAIEnvironmentSubsystem>())
		{
			Subsystem->RegisterInfluenceArea(this);
		}
	}
}

void ANeonAIEnvironmentInfluenceArea::UnregisterFromSubsystem()
{
	if (UWorld* World = GetWorld())
	{
		if (UNeonAIEnvironmentSubsystem* Subsystem = World->GetSubsystem<UNeonAIEnvironmentSubsystem>())
		{
			Subsystem->UnregisterInfluenceArea(this);
		}
	}
}

void ANeonAIEnvironmentInfluenceArea::NotifyBoundsChanged()
{
	if (UWorld* World = GetWorld())
	{
		if (UNeonAIEnvironmentSubsystem* Subsystem = World->GetSubsystem<UNeonAIEnvironmentSubsystem>())
		{
			Subsystem->UpdateInfluenceArea(this);
		}
	}
}
