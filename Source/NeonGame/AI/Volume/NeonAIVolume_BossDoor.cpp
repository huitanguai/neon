#include "NeonAIVolume_BossDoor.h"

#include "NeonAIVolume_FogDoor.h"
#include "AI/Character/NeonAICharacter.h"
#include "AI/Character/NeonAIController.h"
#include "AI/Component/NeonAIHatredComponent.h"
#include "Character/LyraCharacter.h"
#include "Components/BrushComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"

ANeonAIVolume_BossDoor::ANeonAIVolume_BossDoor()
{
	BossDoorMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>("DoorMesh");
	BossDoorMeshComponent->SetupAttachment(GetRootComponent(), "Root");
	
	bReplicates = true;
	bNetLoadOnClient = true;
	GetBrushComponent()->Mobility = EComponentMobility::Movable;
	PrimaryActorTick.bCanEverTick = true;
}

void ANeonAIVolume_BossDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bIsOpenDoor)
	{
		FVector TargetLocation = UKismetMathLibrary::VInterpTo_Constant(GetActorLocation(), MoveLocation, DeltaSeconds, OpenDoorSpeed);
		SetActorLocation(TargetLocation);
		if (TargetLocation == MoveLocation)
		{
			SetActorTickEnabled(false);
		}
	}
}

void ANeonAIVolume_BossDoor::SetOwnerBoss(ANeonAICharacter* InBoss)
{
	//仅Server 
	if (Boss.Get())
	{
		return;
	}
	Boss = InBoss;
	if (Boss.Get())
	{
		Boss->OnCharacterDeath.AddUniqueDynamic(this, &ANeonAIVolume_BossDoor::OnBossDead);
	}
}

void ANeonAIVolume_BossDoor::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams SharedParams;
	SharedParams.bIsPushBased = true;
	
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bIsOpenDoor, SharedParams);
}

void ANeonAIVolume_BossDoor::OnBossDead(ACharacter* Character)
{
	SetBossDoorActive(true);
}

void ANeonAIVolume_BossDoor::SetBossDoorActive(bool bOpenDoor)
{
	if (bIsOpenDoor != bOpenDoor)
	{
		bIsOpenDoor = bOpenDoor;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIsOpenDoor, this);
	}
}
