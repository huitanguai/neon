// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonItemInteractUI.h"
#include "Layout/Geometry.h"
#include "GameFramework/Actor.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "Curves/CurveFloat.h"
#include "Character/LyraCharacter.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonItemInteractUI)


UNeonItemInteractUI::UNeonItemInteractUI(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	
}

void UNeonItemInteractUI::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	InitRichCurve();
	InitTransform = GetRenderTransform();
}


void UNeonItemInteractUI::NativeConstruct()
{
	Super::NativeConstruct();
}


void UNeonItemInteractUI::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	if (!IsCustomTick) return;

	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(PlayerController)) return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(PlayerController->GetPawn());
	if (!IsValid(LC)) return;


	FVector Pos = LC->GetActorLocation();
	float dist = FVector::Dist2D(Pos, UISourcePos);

	if (IsChangeFarNear)
	{
		if (IsFar && dist < ShowIconDist)
		{
			HideFarIcon();
			ShowNearIcon();
			IsFar = false;
		}
		else if (!IsFar && dist >= ShowIconDist)
		{
			HideNearIcon();
			ShowFarIcon();
			IsFar = true;
		}
	}

	float CurScale{ 1.f };
	if (CacheCurve && !CacheCurve->Keys.IsEmpty())
	{
		CurScale = CacheCurve->Eval(dist);
	}
	SetRenderScale(InitTransform.Scale * CurScale);
	Super::NativeTick(MyGeometry, InDeltaTime);
}


void UNeonItemInteractUI::NativeDestruct()
{
	Super::NativeDestruct();
}

void UNeonItemInteractUI::InitRichCurve()
{
	CacheCurve = ScaleByDistCurve.GetRichCurve();
}

void UNeonItemInteractUI::SetIsCustomTick(bool value)
{
	IsCustomTick = value;
}

void UNeonItemInteractUI::SetIsChangeFarNear(bool value)
{
	IsChangeFarNear = value;
}

void UNeonItemInteractUI::ShowInteract_Implementation()
{
}

void UNeonItemInteractUI::HideInteract_Implementation()
{
}

void UNeonItemInteractUI::ShowIcon_Implementation()
{
}

void UNeonItemInteractUI::HideIcon_Implementation()
{
}

void UNeonItemInteractUI::ShowNearIcon_Implementation()
{
}

void UNeonItemInteractUI::HideNearIcon_Implementation()
{
}


void UNeonItemInteractUI::ShowFarIcon_Implementation()
{
}

void UNeonItemInteractUI::HideFarIcon_Implementation()
{
}


void UNeonItemInteractUI::ChangeIcon_Implementation(int32 ItemID, bool IsFull, ANeonItemInteractBase* NewItemInteract)
{
}

