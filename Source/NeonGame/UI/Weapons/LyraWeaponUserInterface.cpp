// Copyright Epic Games, Inc. All Rights Reserved.

#include "LyraWeaponUserInterface.h"

#include "Equipment/LyraEquipmentManagerComponent.h"
#include "GameFramework/Pawn.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Weapons/LyraWeaponInstance.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraWeaponUserInterface)

struct FGeometry;

ULyraWeaponUserInterface::ULyraWeaponUserInterface(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void ULyraWeaponUserInterface::NativeConstruct()
{
	Super::NativeConstruct();
	if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()))
	{
		if (!WeaponSubsystem->OnAnyOneChangeMainHandEquipmentInstance.IsAlreadyBound(this, &ULyraWeaponUserInterface::OnEquipmentInstanceChanged))
		{
			WeaponSubsystem->OnAnyOneChangeMainHandEquipmentInstance.AddDynamic(this, &ULyraWeaponUserInterface::OnEquipmentInstanceChanged);
		}
	}
}

void ULyraWeaponUserInterface::NativeDestruct()
{
	if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(GetWorld()))
	{
		if (WeaponSubsystem->OnAnyOneChangeMainHandEquipmentInstance.IsAlreadyBound(this, &ULyraWeaponUserInterface::OnEquipmentInstanceChanged))
		{
			WeaponSubsystem->OnAnyOneChangeMainHandEquipmentInstance.RemoveDynamic(this, &ULyraWeaponUserInterface::OnEquipmentInstanceChanged);
		}
	}
	Super::NativeDestruct();
}

void ULyraWeaponUserInterface::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	TickDetect(InDeltaTime);
	Super::NativeTick(MyGeometry, InDeltaTime);
}

void ULyraWeaponUserInterface::RefreshWeaponUI_Implementation(ULyraEquipmentInstance* OldEquipmentInstance,
	ULyraEquipmentInstance* NewEquipmentInstance)
{
	if (NewEquipmentInstance != CurrentInstance)
	{
		bNeedTickDetect = true;
	}
	
	if (NewEquipmentInstance)
	{
		if (NewEquipmentInstance != CurrentInstance && NewEquipmentInstance->GetInstigator() != nullptr)
		{
			bNeedTickDetect = false;
			ULyraWeaponInstance* OldWeapon = Cast<ULyraWeaponInstance>(OldEquipmentInstance);
			CurrentInstance = Cast<ULyraWeaponInstance>(NewEquipmentInstance);
			RebuildWidgetFromWeapon();
			OnWeaponChanged(OldWeapon, CurrentInstance);
		}
	}
	else
	{
		if (CurrentInstance != nullptr)
		{
			CurrentInstance = nullptr;
			OnWeaponChanged(nullptr, CurrentInstance);
		}
	}
}

void ULyraWeaponUserInterface::OnEquipmentInstanceChanged_Implementation(ALyraCharacter* Character,
                                                                         ULyraEquipmentInstance* OldEquipmentInstance, ULyraEquipmentInstance* NewEquipmentInstance)
{
	if (ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetOwningPlayerPawn()))
	{
		if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter))
		{
			if (OwnerCharacter == Character)
			{
				RefreshWeaponUI(OldEquipmentInstance,NewEquipmentInstance);
			}
		}
	}
}

void ULyraWeaponUserInterface::TickDetect_Implementation(float DeltaTime)
{
	if (!bNeedTickDetect) return;
	
	if (ALyraCharacter* OwnerCharacter = Cast<ALyraCharacter>(GetOwningPlayerPawn()))
	{
		if (UNeonBlueprintFunctionLibrary::GetPlayerIsStandaloneOrAutonomousProxy(OwnerCharacter))
		{
			if (APawn* Pawn = GetOwningPlayerPawn())
			{
				if (ULyraEquipmentManagerComponent* EquipmentManager = Pawn->FindComponentByClass<ULyraEquipmentManagerComponent>())
				{
					RefreshWeaponUI(CurrentInstance,EquipmentManager->GetFirstInstanceOfType<ULyraWeaponInstance>());
				}
			}
		}
	}
}

void ULyraWeaponUserInterface::RebuildWidgetFromWeapon()
{
	
}

