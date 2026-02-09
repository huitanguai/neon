// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonWeapon3DUI.h"
#include "Layout/Geometry.h"
#include "GameFramework/Actor.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetTextLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanelSlot.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "Weapons/NeonShootWeaponInstance.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "DataRegistrySubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonWeapon3DUI)


UNeonWeapon3DUI::UNeonWeapon3DUI(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{

}

void UNeonWeapon3DUI::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

void UNeonWeapon3DUI::NativeConstruct()
{
	Super::NativeConstruct();
	SetColorChangeValue();
}


void UNeonWeapon3DUI::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(PlayerController)) return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(PlayerController->GetPawn());
	if (!IsValid(LC)) return;
	UNeonWeaponStateComponent* WSC = LC->GetWeaponStateComponent();
	if (!IsValid(WSC)) return;
	RegisterHeatValueChangeEvent(WSC);
	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(WSC->GetActiveEquipItemInstance());
	if (!IsValid(ShootWeaponInstance)) return;

	int32 MagazineAmmo = ShootWeaponInstance -> GetLeftBulletNum();
	int32 SpareAmmo = ShootWeaponInstance->GetSpareBulletNum();

	if (IsValid(TxtNumPresent)) TxtNumPresent->SetText(FText(UKismetTextLibrary::Conv_IntToText(MagazineAmmo)));
	if (IsValid(TxtNumMax)) TxtNumMax->SetText(FText(UKismetTextLibrary::Conv_IntToText(SpareAmmo)));
	
	ChangeWeapon3DUIColor(ShootWeaponInstance);

	if (!bHeatValueSmoothing) return;

	HeatValueCurPercent += bSmoothAdd * SmoothSpeed * InDeltaTime;
	if (IsValid(BarMain)) BarMain->SetPercent(HeatValueCurPercent);
	if ((bSmoothAdd > 0 && HeatValueCurPercent > HeatValueTargetPercent) || (bSmoothAdd < 0 && HeatValueCurPercent < HeatValueTargetPercent))
	{
		bHeatValueSmoothing = false;
	}
}

void UNeonWeapon3DUI::NativeDestruct()
{
	Super::NativeDestruct();
}


void UNeonWeapon3DUI::RegisterHeatValueChangeEvent(UNeonWeaponStateComponent* WeaponStateComponent)
{
	if (HasHeatValueChangeEvent) return;
	WeaponStateComponent->OnWeaponHeatValueChange.AddDynamic(this, &ThisClass::OnHeatValueChangeEvent);
	WeaponStateComponent->OnWeaponChanged.AddDynamic(this, &ThisClass::OnWeaponChangedEvent);
	HasHeatValueChangeEvent = true;
}

void UNeonWeapon3DUI::ChangeWeapon3DUIColor(UNeonShootWeaponInstance* WeaponInstance)
{
	int32 MagazineAmmo = WeaponInstance->GetLeftBulletNum();
	int32 MagazineeSize = WeaponInstance->GetMagazineSize();
	int32 UseAmmo = MagazineeSize - MagazineAmmo;
	if (MagazineAmmo <= 0)
	{
		OnLowAmmo();
		IsLowAmmoing = true;
	}
	else
	{
		if (IsLowAmmoing)
		{
			OnOutLowAmmo();
			IsLowAmmoing = false;
		}
	}

	if ((UseAmmo -= ColorChangeValue1) <= 0 )
	{
		OnShowColor1();
	}
	else if ((UseAmmo -= ColorChangeValue2) <= 0)
	{
		OnShowColor2();
	}
	else if ((UseAmmo -= ColorChangeValue3) <= 0)
	{
		OnShowColor3();
	}
	else if ((UseAmmo -= FlashValue) <= 0)
	{
		OnLowValueFlash();
	}

}

void UNeonWeapon3DUI::OnHeatValueChangeEvent(UNeonShootWeaponInstance* WeaponInstance)
{
	if (!IsValid(WeaponInstance)) return;
	int32 HeatValue = WeaponInstance->GetCurrentHeatValue();
	int32 MaxHeatValue = WeaponInstance->GetMaxHeatValue();
	HeatValueTargetPercent = HeatValue * 1.f / MaxHeatValue;
	HeatValueStartPercent = HeatValueCurPercent;
	bSmoothAdd = HeatValueTargetPercent > HeatValueStartPercent ? 1.f : -1.f;
	bHeatValueSmoothing = true;
}

void UNeonWeapon3DUI::OnWeaponChangedEvent(ULyraWeaponInstance* OldWeaponInstance, ULyraWeaponInstance* NewWeaponInstance)
{
	if (!IsValid(NewWeaponInstance)) return;
	ULyraInventoryItemInstance* weaponItemInst = Cast<ULyraInventoryItemInstance>(NewWeaponInstance->GetInstigator());
	if (!IsValid(weaponItemInst)) return;

	FDataRegistryId ItemRegistryId(FName("Weapon3DUIData"), FName(*FString::FromInt(weaponItemInst->GetItemID())));
	const FWeapon3DUIData* Weapon3DUIData = UDataRegistrySubsystem::Get()->GetCachedItem<FWeapon3DUIData>(ItemRegistryId);
	if (Weapon3DUIData)
	{
		HandleWeapon3DUIDataLoaded(Weapon3DUIData);
	}
	else
	{
		TWeakObjectPtr<UNeonWeapon3DUI> WeakThis = MakeWeakObjectPtr(this);
		UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis](const FDataRegistryAcquireResult& ItemHandle) {
		if (!WeakThis.IsValid())
		{
			return;
		}
		if (const FWeapon3DUIData* Weapon3DUIData = ItemHandle.GetItem<FWeapon3DUIData>())
		{
			WeakThis->HandleWeapon3DUIDataLoaded(Weapon3DUIData);
		}
		}));
	}
}

void UNeonWeapon3DUI::HandleWeapon3DUIDataLoaded(const FWeapon3DUIData* Weapon3DUIData)
{
	ColorChangeValue1 = Weapon3DUIData->ColorChangeValue1;
	ColorChangeValue2 = Weapon3DUIData->ColorChangeValue2;
	ColorChangeValue3 = Weapon3DUIData->ColorChangeValue3;
	FlashValue = Weapon3DUIData->FlashValue;
}

void UNeonWeapon3DUI::SetColorChangeValue()
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(PlayerController)) return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(PlayerController->GetPawn());
	if (!IsValid(LC)) return;
	UNeonWeaponStateComponent* WSC = LC->GetWeaponStateComponent();
	if (!IsValid(WSC)) return;
	RegisterHeatValueChangeEvent(WSC);
	UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(WSC->GetActiveEquipItemInstance());
	if (!IsValid(ShootWeaponInstance)) return;
	ULyraInventoryItemInstance* weaponItemInst = Cast<ULyraInventoryItemInstance>(ShootWeaponInstance->GetInstigator());
	if (!IsValid(weaponItemInst)) return;

	FDataRegistryId ItemRegistryId(FName("Weapon3DUIData"), FName(*FString::FromInt(weaponItemInst->GetItemID())));
	const FWeapon3DUIData* Weapon3DUIData = UDataRegistrySubsystem::Get()->GetCachedItem<FWeapon3DUIData>(ItemRegistryId);
	if (Weapon3DUIData)
	{
		HandleWeapon3DUIDataLoaded(Weapon3DUIData);
	}
	else
	{
		TWeakObjectPtr<UNeonWeapon3DUI> WeakThis = MakeWeakObjectPtr(this);
		UDataRegistrySubsystem::Get()->AcquireItem(ItemRegistryId, FDataRegistryItemAcquiredCallback::CreateLambda([WeakThis](const FDataRegistryAcquireResult& ItemHandle) {
		if (!WeakThis.IsValid())
		{
			return;
		}
		if (const FWeapon3DUIData* Weapon3DUIData = ItemHandle.GetItem<FWeapon3DUIData>())
		{
			WeakThis->HandleWeapon3DUIDataLoaded(Weapon3DUIData);
		}
		}));
	}
}

