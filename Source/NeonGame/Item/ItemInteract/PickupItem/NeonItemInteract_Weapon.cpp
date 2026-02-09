// Copyright Epic Games, Inc. All Rights Reserved.


#include "NeonItemInteract_Weapon.h"
#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "TimerManager.h"
#include "Item/ItemData.h"
#include "Item/NeonBackpackComponent.h"
#include "Item/ItemManagerSubsystem.h"
#include "Item/NeonItemGlobalGameSetting.h"
#include "DataRegistrySubsystem.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerState.h"
#include "Player/LyraPlayerController.h"
#include "Player/NeonPlayerRespawnComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/InventoryFragment_SetStats.h"
#include "Inventory/InventoryFragment_PickupIcon.h"
#include "Inventory/LyraInventoryItemDefinition.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "Weapons/LyraWeaponInstance.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "Weapons/NeonWeaponGlobalGameSetting.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonItemInteract_Weapon)

class FLifetimeProperty;
class UNiagaraSystem;
class USoundBase;
struct FHitResult;

void ANeonItemInteract_Weapon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (LeastThrowAwayTime > 0)
	{
		LeastThrowAwayTime -= DeltaTime;
		return;
	}

	ENetMode AcNetMode = GetNetMode();
	if (AcNetMode == ENetMode::NM_Client)
	{
		if (ItemMesh->GetRelativeLocation().SizeSquared() < MeshRelativeSqdist + 4.f)
		{
			EndInteractTick(StaticClass()->GetFName());
			IsReadyBeInteract = true;
		}
		FVector Velocity = ItemMesh->GetPhysicsLinearVelocity();
		if (Velocity.SizeSquared() < 16.f)
		{
			FVector AngularVelocity = ItemMesh->GetPhysicsAngularVelocityInDegrees();
			if (Velocity.SizeSquared() < 1.f)
			{
				StopThrowAwayOldWeapon();
			}
		}
		return;
	}

	if (CloseReplicatedTime > 0)
	{
		CloseReplicatedTime -= DeltaTime;
		if (CloseReplicatedTime <= 0)
		{
			CloseCustomReplicate();
		}
		return;
	}


}

void ANeonItemInteract_Weapon::OnConstruction(const FTransform& Transform)
{
	IsReadyBeInteract = false;
	ConstructionCustomComponents();
}

bool ANeonItemInteract_Weapon::OnInteractOverlapBegin(AActor* OtherActor)
{
	if (IsCoolDown()) return false;
	if (IsEmpty()) return false;;
	if (AbleInteractActors.Contains(OtherActor)) return false;;
	ENetMode AcNetMode = OtherActor->GetNetMode();
	ENetRole AcLocalRole = OtherActor->GetLocalRole();
	if (AcNetMode == ENetMode::NM_DedicatedServer) return false;;
	if (AcLocalRole == ENetRole::ROLE_SimulatedProxy)  return false;;
	ALyraCharacter* LC = Cast<ALyraCharacter>(OtherActor);
	if (!IsValid(LC)) return false;;
	if (!LC->IsLocallyControlled()) return false;
	if (!CheckInteract(LC)) return false;
	BindInteractAction(LC);
	ShowItemInteract(LC);
	return true;
}

bool ANeonItemInteract_Weapon::CheckVisible(APawn* ReceivingPawn)
{

	return IsReadyBeInteract;
}

bool ANeonItemInteract_Weapon::CheckInteract_Implementation(ALyraCharacter* ReceivingCharacter)
{
	if (IsThrowAwaying) return false;
	
	if(ItemMesh->GetRelativeLocation().SizeSquared() > MeshRelativeSqdist + 100.f)  return false;

	return true;

}

bool ANeonItemInteract_Weapon::IsFull(APawn* ReceivingPawn)
{
	return false;
}

void ANeonItemInteract_Weapon::OnConstructionCustomComp()
{
	MeshRelativeSqdist = ItemMesh->GetRelativeLocation().SizeSquared();
	ENetMode AcNetMode = GetNetMode();
	if (AcNetMode == ENetMode::NM_Client)
	{
		//客户端判断是否落地
		LeastThrowAwayTime = 0.3;
		StartInteractTick(StaticClass()->GetFName());
		if (!IsThrowAway)
		{
			IsReadyBeInteract = true;
		}
		else
		{
			this->ItemMesh->SetSimulatePhysics(true);
		}
		return;
	}

	if (!IsThrowAway)
	{
		IsReadyBeInteract = true;
		return;
	}

	this->RemainingTimes = 1;
	IsThrowAwaying = true;
	//SetReplicateMovement(true);

	this->ItemMesh->SetIsReplicated(true);
	const UNeonItemGlobalGameSetting* ItemGlobalGameSetting = GetDefault<UNeonItemGlobalGameSetting>();
	if (IsValid(ItemGlobalGameSetting))
	{
		this->ItemMesh->SetCollisionProfileName(ItemGlobalGameSetting->InteractItemProfile);
	}
	this->ItemMesh->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	this->ItemMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	this->ItemMesh->SetEnableGravity(true);
	LeastThrowAwayTime = 0.2;
	StartInteractTick(StaticClass()->GetFName());
}

void ANeonItemInteract_Weapon::ThrowAwayOldWeapon(ULyraEquipmentInstance* EquipmentInstance)
{
	if (!IsValid(EquipmentInstance)) return;
	AActor* Actor = EquipmentInstance->GetShowActor();
	if (!IsValid(Actor)) return;
	ULyraInventoryItemInstance* OldInstance = Cast<ULyraInventoryItemInstance>(EquipmentInstance->GetInstigator());
	if (!IsValid(OldInstance)) return;
	FTransform DropTransform(Actor->GetTransform());
	int32 DropItemID = OldInstance->GetItemID();
	ANeonItemInteract_Weapon* NewActor = Cast<ANeonItemInteract_Weapon>(UNeonBlueprintFunctionLibrary::CreateItemInteractByID(GetWorld(), DropItemID, DropTransform));
	if (!IsValid(NewActor)) return;
	NewActor->IsThrowAway = true;
	NewActor->DoThrowAwayData(OldInstance);
}

void ANeonItemInteract_Weapon::StopThrowAwayOldWeapon()
{
	this->ItemMesh->SetSimulatePhysics(false);
	this->SetItemMeshCollision();
	FVector pos{ ItemMesh->GetComponentLocation() };
	ItemMesh->SetRelativeLocation(FVector::ZeroVector);
	SetActorLocation(pos);
	IsThrowAwaying = false;
	IsReadyBeInteract = true;
	CloseReplicatedTime = 5.f;
}

void ANeonItemInteract_Weapon::CloseCustomReplicate()
{
	EndInteractTick(StaticClass()->GetFName());
	ItemMesh->SetIsReplicated(false);
	SetReplicateMovement(false);
	CloseReplicatedTime = -1.f;
}
