// Copyright Epic Games, Inc. All Rights Reserved.


#include "NeonItemWithPadSpawner.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Equipment/LyraPickupDefinition.h"
#include "GameFramework/Pawn.h"
#include "Inventory/InventoryFragment_SetStats.h"
#include "Kismet/GameplayStatics.h"
#include "LyraLogChannels.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "Item/ItemData.h"
#include "DataRegistrySubsystem.h"
#include "AkGameplayStatics.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonItemWithPadSpawner)

class FLifetimeProperty;
class UNiagaraSystem;
class USoundBase;
struct FHitResult;

// Sets default values
ANeonItemWithPadSpawner::ANeonItemWithPadSpawner()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	RootComponent = CollisionVolume = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionVolume"));
	CollisionVolume->InitCapsuleSize(80.f, 80.f);
	CollisionVolume->OnComponentBeginOverlap.AddDynamic(this, &ANeonItemWithPadSpawner::OnOverlapBegin);

	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	PadMesh->SetupAttachment(RootComponent);

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	ItemMesh->SetupAttachment(RootComponent);

	ItemMeshRotationSpeed = 40.0f;
	CoolDownTime = 30.0f;
	CheckExistingOverlapDelay = 0.25f;
	bIsItemAvailable = true;
	bReplicates = true;
}

// Called when the game starts or when spawned
void ANeonItemWithPadSpawner::BeginPlay()
{
	Super::BeginPlay();

	TWeakObjectPtr<ANeonItemWithPadSpawner> WeakThis = MakeWeakObjectPtr(this);
	FDataRegistryId ItemRegistryId(FName("ItemList"), FName(*FString::FromInt(ItemID)));
	if (!UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, this](const FDataRegistryAcquireResult& ItemHandle) {
		if (WeakThis.IsValid())
		{
			auto prt = WeakThis.Get();

			if (const FItemData* ItemData = ItemHandle.GetItem<FItemData>())
			{
				prt->CoolDownTime = ItemData->SpawnCoolDownSeconds;
			}
		}})))
	{
		if (const UWorld* World = GetWorld())
		{
			if (!World->IsPlayingReplay())
			{
				NEON_UE_LOG(this, LogLyra, Error, TEXT("'%s' does not have a valid weapon definition! Make sure to set this data on the instance!"), *GetNameSafe(this));
			}
		}
	}
}

void ANeonItemWithPadSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CoolDownTimerHandle);
		World->GetTimerManager().ClearTimer(CheckOverlapsDelayTimerHandle);
	}
	
	Super::EndPlay(EndPlayReason);
}

// Called every frame
void ANeonItemWithPadSpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	//Update the CoolDownPercentage property to drive respawn time indicators
	UWorld* World = GetWorld();
	if (World->GetTimerManager().IsTimerActive(CoolDownTimerHandle))
	{
		CoolDownPercentage = 1.0f - World->GetTimerManager().GetTimerRemaining(CoolDownTimerHandle)/CoolDownTime;
	}

	ItemMesh->AddRelativeRotation(FRotator(0.0f, World->GetDeltaSeconds() * ItemMeshRotationSpeed, 0.0f));
}

void ANeonItemWithPadSpawner::OnConstruction(const FTransform& Transform)
{

	TWeakObjectPtr<ANeonItemWithPadSpawner> WeakThis = MakeWeakObjectPtr(this);
	FDataRegistryId ItemRegistryId(FName("ItemList"), FName(*FString::FromInt(ItemID)));
	UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, this](const FDataRegistryAcquireResult& ItemHandle) {
	if (WeakThis.IsValid())
	{
		auto prt = WeakThis.Get();
		if (const FItemData* ItemData = ItemHandle.GetItem<FItemData>())
		{
			UStaticMesh* Mesh = ItemData->DisplayMesh.LoadSynchronous();
			if (nullptr == Mesh)
			{
				return;
			}
			prt->ItemMesh->SetStaticMesh(Mesh);
			prt->ItemMesh->SetRelativeLocation(ItemData->ItemMeshOffset);
			prt->ItemMesh->SetRelativeScale3D(ItemData->ItemMeshScale);
		}
	}}));
}

void ANeonItemWithPadSpawner::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepHitResult)
{
	APawn* OverlappingPawn = Cast<APawn>(OtherActor);
	if (GetLocalRole() == ROLE_Authority && bIsItemAvailable && OverlappingPawn != nullptr)
	{
		AttemptPickUpItem(OverlappingPawn);
	}
}

void ANeonItemWithPadSpawner::CheckForExistingOverlaps()
{
	TArray<AActor*> OverlappingActors;
	GetOverlappingActors(OverlappingActors, APawn::StaticClass());

	for (AActor* OverlappingActor : OverlappingActors)
	{
		AttemptPickUpItem(Cast<APawn>(OverlappingActor));
	}
}

void ANeonItemWithPadSpawner::AttemptPickUpItem_Implementation(APawn* Pawn)
{
	if (GetLocalRole() == ROLE_Authority && bIsItemAvailable && UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Pawn))
	{
		//Attempt to grant the weapon
		if (ItemID > 0 && GiveItem(ItemID, Pawn))
		{
			//Weapon picked up by pawn
			bIsItemAvailable = false;
			SetItemPickupVisibility(false);
			PlayPickupEffects();
			StartCoolDown();
		}	
	}
}

void ANeonItemWithPadSpawner::StartCoolDown()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(CoolDownTimerHandle, this, &ANeonItemWithPadSpawner::OnCoolDownTimerComplete, CoolDownTime);
	}
}

void ANeonItemWithPadSpawner::ResetCoolDown()
{
	UWorld* World = GetWorld();

	if (World)
	{
		World->GetTimerManager().ClearTimer(CoolDownTimerHandle);
	}

	if (GetLocalRole() == ROLE_Authority)
	{
		bIsItemAvailable = true;
		PlayRespawnEffects();
		SetItemPickupVisibility(true);

		if (World)
		{
			World->GetTimerManager().SetTimer(CheckOverlapsDelayTimerHandle, this, &ANeonItemWithPadSpawner::CheckForExistingOverlaps, CheckExistingOverlapDelay);
		}
	}

	CoolDownPercentage = 0.0f;
}

void ANeonItemWithPadSpawner::OnCoolDownTimerComplete()
{
	ResetCoolDown();
}

void ANeonItemWithPadSpawner::SetItemPickupVisibility(bool bShouldBeVisible)
{
	ItemMesh->SetVisibility(bShouldBeVisible, true);
}

void ANeonItemWithPadSpawner::PlayPickupEffects_Implementation()
{


	TWeakObjectPtr<ANeonItemWithPadSpawner> WeakThis = MakeWeakObjectPtr(this);
	FDataRegistryId ItemRegistryId(FName("ItemList"), FName(*FString::FromInt(ItemID)));
	UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, this](const FDataRegistryAcquireResult& ItemHandle) {
	if (WeakThis.IsValid())
	{
		auto prt = WeakThis.Get();
		if (const FItemData* ItemData = ItemHandle.GetItem<FItemData>())
		{
			if (!ItemData->PickedUpSound.IsNull())
			{
				UAkGameplayStatics::PostEvent(ItemData->PickedUpSound.LoadSynchronous(), nullptr, 0, FOnAkPostEventCallback());
			}
			UNiagaraSystem* PickupEffect = ItemData->PickedUpEffect.LoadSynchronous();
			if (PickupEffect != nullptr)
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, PickupEffect, ItemMesh->GetComponentLocation());
			}
		}
	}}));
}

void ANeonItemWithPadSpawner::PlayRespawnEffects_Implementation()
{

	TWeakObjectPtr<ANeonItemWithPadSpawner> WeakThis = MakeWeakObjectPtr(this);
	FDataRegistryId ItemRegistryId(FName("ItemList"), FName(*FString::FromInt(ItemID)));
	UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis, this](const FDataRegistryAcquireResult& ItemHandle) {
		if (WeakThis.IsValid())
		{
			auto prt = WeakThis.Get();
			if (const FItemData* ItemData = ItemHandle.GetItem<FItemData>())
			{
			}
		}}));
}

void ANeonItemWithPadSpawner::OnRep_ItemAvailable()
{
	if (bIsItemAvailable)
	{
		PlayRespawnEffects();
		SetItemPickupVisibility(true);
	}
	else
	{
		SetItemPickupVisibility(false);
		StartCoolDown();
		PlayPickupEffects();
	}	
}

void ANeonItemWithPadSpawner::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANeonItemWithPadSpawner, bIsItemAvailable);
}

int32 ANeonItemWithPadSpawner::GetDefaultStatFromItemID(const int32 ItemConfigID, FGameplayTag StatTag)
{
	const FDataRegistryId ItemRegistryId(FName("ItemList"), FName(*FString::FromInt(ItemConfigID)));
	const FItemData* ItemData = UDataRegistrySubsystem::Get()->GetCachedItem<FItemData>(ItemRegistryId);
	if (ItemData)
	{
		const int32* StatPtr = ItemData->InitialItemStats.Find(StatTag);
		if(StatPtr) return *StatPtr;
	}
	return 0;
}
