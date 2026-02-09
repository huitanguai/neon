// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIBasePOIActor.h"

#include "AI/NeonAILog.h"
#include "AI/NeonAICommon.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Spawn/NeonAISpawnSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"

#include "UObject/ConstructorHelpers.h"
#include "Components/BillboardComponent.h"
#include "Engine/Texture2D.h"


#if WITH_EDITOR

#include "DrawDebugHelpers.h"
#include "Editor.h"
#include "Subsystems/EditorActorSubsystem.h"

#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"

#endif //WITH_EDITOR

#define LOCTEXT_NAMESPACE "ANeonAIBasePOIActor"

ANeonAIBasePOIActor::ANeonAIBasePOIActor()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("DefaultSceneRoot");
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
				: NavigationTextureObject(TEXT("/Engine/EditorResources/S_Actor"))
				, ID_Navigation(TEXT("POIActor"))
				, NAME_Navigation(NSLOCTEXT("NeonAIBasePOIActor", "POIActor", "POIActor"))
			{
			}
		};
		static FConstructorStatics ConstructorStatics;

		if (SceneViewSprite)
		{
			SceneViewSprite->Sprite = ConstructorStatics.NavigationTextureObject.Get();
			SceneViewSprite->SetRelativeScale3D(FVector(2.0f, 2.0f, 1.0f));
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

bool ANeonAIBasePOIActor::IsActive_Implementation() const
{
	return false;
}

void ANeonAIBasePOIActor::SetActive_Implementation(bool bActive)
{
}

void ANeonAIBasePOIActor::SetPause_Implementation(bool bPause)
{
}
