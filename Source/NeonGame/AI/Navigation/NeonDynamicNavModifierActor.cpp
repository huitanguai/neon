#include "AI/Navigation/NeonDynamicNavModifierActor.h"
#include "Components/StaticMeshComponent.h"
#include "NavAreas/NavArea_Null.h"
#include "NavAreas/NavArea_Default.h"

ANeonDynamicNavModifierActor::ANeonDynamicNavModifierActor()
{
	PrimaryActorTick.bCanEverTick = true; // Allow ticking for subclasses if needed (e.g. Test)

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	RootComponent = MeshComponent;

	ModifierComponent = CreateDefaultSubobject<UNeonNavModifierComponent>(TEXT("ModifierComponent"));
}

void ANeonDynamicNavModifierActor::BeginPlay()
{
	Super::BeginPlay();

	if (MeshComponent)
	{
		CachedCollisionType = MeshComponent->GetCollisionEnabled();
	}

	bIsLocked = bStartBlocked;
	if (bStartBlocked)
	{
		LockPassage();
	}
	else
	{
		UnlockPassage();
	}
}

void ANeonDynamicNavModifierActor::UnlockPassage()
{
	if (ModifierComponent)
	{
		ModifierComponent->SetAreaClass(UNavArea_Default::StaticClass());
	}

	if (MeshComponent)
	{
		// Disable collision to allow physical passage
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	bIsLocked = false;
}

void ANeonDynamicNavModifierActor::LockPassage()
{
	if (ModifierComponent)
	{
		ModifierComponent->SetAreaClass(UNavArea_Null::StaticClass());
	}

	if (MeshComponent)
	{
		// Restore collision to block physical passage
		MeshComponent->SetCollisionEnabled(CachedCollisionType);
	}

	bIsLocked = true;
}

void ANeonDynamicNavModifierActor::TogglePassage()
{
	if (bIsLocked)
	{
		UnlockPassage();
	}
	else
	{
		LockPassage();
	}
}
