
#include "NeonRestartSpawnVolume.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/ArrowComponent.h"
#include "Engine/Texture2D.h"
#include "Components/CapsuleComponent.h"
#include "Components/BillboardComponent.h"
#include "Kismet/KismetMathLibrary.h"

////////////////////////////////////////ANeonRestartSpawnPoint///////////////////////////////////////////////////
ANeonRestartSpawnPoint::ANeonRestartSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	bIsEditorOnlyActor = false;
	//bNetLoadOnClient = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneComp"));
	if(RootComponent != nullptr)
	{
		RootComponent->bHiddenInGame = true;
		RootComponent->SetShouldUpdatePhysicsVolume(false);
		RootComponent->Mobility = EComponentMobility::Static;
		SetRootComponent(RootComponent);
	}

#if WITH_EDITOR
	SpriteComponent = CreateDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (!IsRunningCommandlet() && SpriteComponent != nullptr)
	{
		// Structure to hold one-time initialization
		struct FConstructorStatics
		{
			ConstructorHelpers::FObjectFinderOptional<UTexture2D> IconTextureObject;
			FName AISpawnPoint;
			FText AISpawnPointName;
			FConstructorStatics()
				: IconTextureObject(TEXT("/Engine/EditorResources/Spawn_Point"))
				, AISpawnPoint(TEXT("AISpawnPoint"))
				, AISpawnPointName(NSLOCTEXT("SpriteCategory", "AISpawnPoint", "AISpawnPoint"))
			{
			}
		};
		static FConstructorStatics ConstructorStatics;
		SpriteComponent->Sprite = ConstructorStatics.IconTextureObject.Get();

		SpriteComponent->bHiddenInGame = true;
		SpriteComponent->bIsScreenSizeScaled = true;
		SpriteComponent->SpriteInfo.Category = ConstructorStatics.AISpawnPoint;
		SpriteComponent->SpriteInfo.DisplayName = ConstructorStatics.AISpawnPointName;
		SpriteComponent->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		SpriteComponent->SetShouldUpdatePhysicsVolume(false);
		SpriteComponent->Mobility = EComponentMobility::Static;
		SpriteComponent->SetupAttachment(GetRootComponent());
	}

	ArrowComponent = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (ArrowComponent)
	{
		ArrowComponent->SetupAttachment(GetRootComponent());
		ArrowComponent->ArrowSize = 1.0f;
		ArrowComponent->bTreatAsASprite = true;
		ArrowComponent->bIsEditorOnly = true;
		ArrowComponent->SetArrowColor(FColor(0, 200, 255));
		ArrowComponent->bIsScreenSizeScaled = true;
	}
#endif //WITH_EDITOR
}

////////////////////////////////////////ANeonRestartSpawnVolume///////////////////////////////////////////////////
ANeonRestartSpawnVolume::ANeonRestartSpawnVolume(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	
}

void ANeonRestartSpawnVolume::BeginPlay()
{
	Super::BeginPlay();
}



bool ANeonRestartSpawnVolume::GetSpawnLocation(FTransform& OutTransform)
{
	if (!CustomSpawnPoints.IsEmpty())
	{
		auto NavPoint = CustomSpawnPoints[0].Get();
		if (IsValid(NavPoint))
		{
			OutTransform = NavPoint->GetTransform();
			return true;
		}
	}

	return false;
}
