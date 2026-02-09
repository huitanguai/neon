// Copyright Epic Games, Inc. All Rights Reserved.


#include "NeonItemInteract_UltCharges.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Item/NeonBackpackComponent.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Character/LyraCharacter.h"
#include "Player/LyraPlayerController.h"
#include "AbilitySystem/Abilities/Ultimate/SkillBar/NeonSkillBarComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"




#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonItemInteract_UltCharges)

class FLifetimeProperty;
class UNiagaraSystem;
class USoundBase;
struct FHitResult;

void ANeonItemInteract_UltCharges::OnAddItem(ALyraCharacter* ReceCharacter, int32 AddItemID, int32 Amount)
{
	if (!IsValid(ReceCharacter)) return;
	ULyraInventoryManagerComponent* IMC = ReceCharacter->GetInventoryManagerComponent();
	if (!IsValid(IMC))	return;
	FLyraInventoryChangeMessage Message;
	Message.InventoryOwner = IMC;
	Message.Delta = Amount;
	Message.ItemID = AddItemID;
	Message.CurChangeReason = EInventoryChangeReason::PickUp;
	UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(this);
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	MessageSystem.BroadcastMessage(GlobalSettings->MessageTag_Interact_AddItem, Message);
}
