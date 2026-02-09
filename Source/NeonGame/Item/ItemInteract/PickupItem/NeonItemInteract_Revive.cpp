// Copyright Epic Games, Inc. All Rights Reserved.


#include "NeonItemInteract_Revive.h"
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
#include "Item/ItemInteractData.h"
#include "DataRegistrySubsystem.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerState.h"
#include "Player/LyraPlayerController.h"
#include "GameFramework/GameStateBase.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/InventoryFragment_SetStats.h"
#include "AbilitySystem/Abilities/LyraGameplayAbility.h"
#include "AbilitySystem/LyraAbilitySystemComponent.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonItemInteract_Revive)

class FLifetimeProperty;
class UNiagaraSystem;
class USoundBase;
struct FHitResult;


void ANeonItemInteract_Revive::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!IsThisClassTick(StaticClass()->GetFName())) return;
	SameItemIDRemainingCDTime -= DeltaTime;
	if (SameItemIDRemainingCDTime <= 0.f)
	{
		CompleteSameItemIDSingleCoolDown();
	}
}

bool ANeonItemInteract_Revive::CheckVisible(APawn* ReceivingPawn)
{
	return Super::CheckVisible(ReceivingPawn);
}

void ANeonItemInteract_Revive::OnAddItem(ALyraCharacter* ReceCharacter, int32 AddItemID, int32 Amount)
{
	UWorld* World = GetWorld();
	check(World);
	double CurrentTime = GetWorld()->GetTimeSeconds();
	ALyraPlayerState* PS = ReceCharacter->GetLyraPlayerState();
	if (!IsValid(PS)) return;
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
	if (nullptr != ItemManagerSubsystem)
	{
		UItemInteractDataBase* InteractData = GetItemInteractData(PS->GetPlayerUID(), ItemID);
		UItemInteractData_Record* InteractData_Record = Cast<UItemInteractData_Record>(InteractData);
		if (nullptr != InteractData_Record)
		{
			InteractData_Record->LastInteractTime = CurrentTime;
		}
		ItemManagerSubsystem->SetItemInteractData(PS->GetPlayerUID(), ItemID, InteractData_Record);
	}
	HideInteractUI();
	DoSameItemIDSingleCoolDown(SameItemIDSingleInteractCD);
}

bool ANeonItemInteract_Revive::CheckInteract_Implementation(ALyraCharacter* ReceivingCharacter)
{
	if (!IsValid(ReceivingCharacter)) return false;
	ALyraPlayerState* PS = ReceivingCharacter->GetLyraPlayerState();
	if (!IsValid(PS)) return false;
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
	if (!IsValid(ItemManagerSubsystem)) return false;
	UItemInteractDataBase* InteractData = GetItemInteractData(PS->GetPlayerUID(), ItemID);
	UItemInteractData_Record* InteractData_Record = Cast<UItemInteractData_Record>(InteractData);
	double CurrentTime = GetWorld()->GetTimeSeconds();
	if (InteractData_Record && InteractData_Record->LastInteractTime + SameItemIDSingleInteractCD > CurrentTime)
	{
		DoSameItemIDSingleCoolDown(SameItemIDSingleInteractCD - (CurrentTime - InteractData_Record->LastInteractTime));
		return false;
	}
	return Super::CheckInteract_Implementation(ReceivingCharacter);
}

UItemInteractDataBase* ANeonItemInteract_Revive::GetItemInteractData(int64 PlayerUID, int32 ConfigID)
{
	UItemManagerSubsystem* ItemManagerSubsystem = UItemManagerSubsystem::Get(this);
	if (nullptr == ItemManagerSubsystem)
	{
		return nullptr;
	}
	UItemInteractDataBase* InteractData = ItemManagerSubsystem->GetItemInteractData(PlayerUID, ConfigID);
	if (nullptr != InteractData)
	{
		return InteractData;
	}
	UItemInteractData_Record* InteractData_Record = NewObject<UItemInteractData_Record>();
	return InteractData_Record;
}

void ANeonItemInteract_Revive::DoSameItemIDSingleCoolDown(float SingleRemainingCDTime)
{
	ENetMode AcNetMode = GetNetMode();
	ENetRole AcLocalRole = GetLocalRole();
	if (AcNetMode == ENetMode::NM_DedicatedServer) return;
	SameItemIDRemainingCDTime = SingleRemainingCDTime;
	StartInteractTick(StaticClass()->GetFName());
}

void ANeonItemInteract_Revive::CompleteSameItemIDSingleCoolDown()
{
	ENetMode AcNetMode = GetNetMode();
	ENetRole AcLocalRole = GetLocalRole();
	if (AcNetMode == ENetMode::NM_DedicatedServer) return;
	SameItemIDRemainingCDTime = -1.f;
	if (NS_CDLoading && NS_CDLoading->GetAsset()) NS_CDLoading->Deactivate();
	EndInteractTick(StaticClass()->GetFName());
	RefreshUIState();
}