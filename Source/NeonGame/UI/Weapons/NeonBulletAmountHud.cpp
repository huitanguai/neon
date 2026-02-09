// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonBulletAmountHud.h"
#include "Layout/Geometry.h"
#include "GameFramework/Actor.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "AbilitySystemComponent.h"
#include "Character/LyraCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetTextLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanelSlot.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "Weapons/LyraWeaponInstance.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "Weapons/NeonGlobalWeaponSubsystem.h"
#include "Equipment/LyraQuickBarComponent.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "Inventory/LyraInventoryManagerComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonBulletAmountHud)


UNeonBulletAmountHud::UNeonBulletAmountHud(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{

}

void UNeonBulletAmountHud::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	RegisterBulletAmountHudTagEvent();
	InitTransform = GetRenderTransform();
}

void UNeonBulletAmountHud::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Visible);
	if(CanvasPanel) CanvasPanel->SetVisibility(ESlateVisibility::Collapsed);
	ADSTagHandle.Reset();
	ADSTagHandle.Reset();
	APlayerController* PC = Cast<APlayerController>(GetOwningPlayer());
	if (PC)
	{
		PC->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);
	}
}


void UNeonBulletAmountHud::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!ADSTagHandle.IsValid() || !ADSTagHandle.IsValid())
	{
		RegisterBulletAmountHudTagEvent();
	}

	FVector WeaponPos = FVector(0);
	FVector2D ScreenPosition;
	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(PlayerController)) return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(PlayerController->GetPawn());
	if (!IsValid(LC)) return;


	UNeonWeaponStateComponent* WSC = LC->GetWeaponStateComponent();
	bool hasPos  = WSC->GetCurrentShootWeaponBullet3DUILocation(WeaponPos);
	if (!hasPos && CanvasPanel && CanvasPanel->GetVisibility() != ESlateVisibility::Collapsed)
	{
		CanvasPanel->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	if (hasPos && CanvasPanel && CanvasPanel->GetVisibility() != ESlateVisibility::Visible)
	{
		CanvasPanel->SetVisibility(ESlateVisibility::Visible);
	}


	bool result = PlayerController->ProjectWorldLocationToScreen(WeaponPos, ScreenPosition);
	float scale = UWidgetLayoutLibrary::GetViewportScale(this);
	ScreenPosition = ScreenPosition / scale;
	if (!IsAiming) ScreenPosition = ScreenPosition + ShoulderShotOffset;
	SetRenderTranslation(InitTransform.Translation + ScreenPosition);
}

void UNeonBulletAmountHud::NativeDestruct()
{
	Super::NativeDestruct();

	if (ADSTagHandle.IsValid())
	{
		ADSTagHandle.Reset();
	}
	if (GunFireHandle.IsValid())
	{
		GunFireHandle.Reset();
	}
}

void UNeonBulletAmountHud::OnAffectTagChange(const FGameplayTag Tag, int32 IsAdd)
{
	if (bool(IsAdd) && CanvasPanel && CanvasPanel->GetVisibility() != ESlateVisibility::Visible)
	{
		CanvasPanel->SetVisibility(ESlateVisibility::Visible);
	}

	if (Tag == UNeonGameplayGlobalGameSetting::GetEventTagMovementADS())
	{
		IsAiming = bool(IsAdd);
	}
	if (bool(IsAdd))
	{
		SetStartPos();
	}
	OnAffectTagChangeEvent(Tag, bool(IsAdd));
}

void UNeonBulletAmountHud::RegisterBulletAmountHudTagEvent()
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(PlayerController)) return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(PlayerController->GetPawn());
	if (!IsValid(LC)) return;
	UNeonWeaponStateComponent* WeaponStateComponent = LC->GetWeaponStateComponent();
	if (!IsValid(WeaponStateComponent)) return;

	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();

	auto Asc = LC->GetAbilitySystemComponent();
	if (!IsValid(Asc))return;
	if (!ADSTagHandle.IsValid()) {
		ADSTagHandle = Asc->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetEventTagMovementADS(), EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::OnAffectTagChange);
	}
	//Asc->RegisterGameplayTagEvent(GlobalSettings->EventTag_Movement_Reload, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::OnAffectTagChange);
	if (!GunFireHandle.IsValid())
	{
		GunFireHandle = Asc->RegisterGameplayTagEvent(UNeonGameplayGlobalGameSetting::GetEventTagMovementGunFire(), EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::OnAffectTagChange);
	}

	if (GunFireHandle.IsValid() && ADSTagHandle.IsValid())
	{
		if (GetVisibility() == ESlateVisibility::Visible && CanvasPanel && CanvasPanel->GetVisibility() == ESlateVisibility::Collapsed)
		{
			SetVisibility(ESlateVisibility::Collapsed);
			CanvasPanel->SetVisibility(ESlateVisibility::Visible);
		}
	}

	RegisterWeaponStateComponentgEvent(WeaponStateComponent);
	
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	InventoryStackEventHandle = MessageSubsystem.RegisterListener(FGameplayTag::RequestGameplayTag(FName(TEXT("Lyra.Inventory.Message.StackChanged"))), this, &ThisClass::OnInventoryStackChanged);
	
	if (UNeonGlobalWeaponSubsystem* WeaponSubsystem = UNeonGlobalWeaponSubsystem::Get(this))
	{
		WeaponSubsystem->OnCharacterWeaponStateComponentInit.AddUniqueDynamic(this, &ThisClass::OnCharacterWeaponStateComponentInitEvent);
	}
}

void UNeonBulletAmountHud::OnInventoryStackChanged(FGameplayTag Channel, const FLyraInventoryChangeMessage& Payload)
{
	// int32 ItemID = Payload.ItemID;
	// APlayerController* PlayerController = GetOwningPlayer();
	// if (!IsValid(PlayerController)) return;
	// ALyraCharacter* LC = Cast<ALyraCharacter>(PlayerController->GetPawn());
	// if (!IsValid(LC)) return;
	// UNeonWeaponStateComponent* WSC = LC->GetWeaponStateComponent();
	// if (!IsValid(WSC)) return;
	// UNeonShootWeaponInstance* ShootWeaponInstance = Cast<UNeonShootWeaponInstance>(WSC->GetActiveEquipItemInstance());
	// if (!IsValid(ShootWeaponInstance)) return;
	// UNeonShootWeaponDataAsset* ShootWeaponData = Cast<UNeonShootWeaponDataAsset>(ShootWeaponInstance->GetWeaponData());
	// if (!IsValid(ShootWeaponData)) return;
	// if (ItemID != ShootWeaponData->ConsumeItemID) return;
	// int32 MagazineAmmo = ShootWeaponInstance->GetLeftBulletNum();
	// int32 SpareAmmo = Payload.NewCount;
	// SetAmmoValue(MagazineAmmo, SpareAmmo);
}

void UNeonBulletAmountHud::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	ALyraCharacter* OldCharacter = Cast<ALyraCharacter>(OldPawn);
	if (IsValid(OldCharacter)) {
		if (IsValid(OldCharacter) && OldCharacter->GetHealthComponent())
		{
			OldCharacter->GetHealthComponent()->OnDeathStarted.RemoveDynamic(this, &ThisClass::OnDeathStartedEvent);
		}
	}
	ALyraCharacter* NewCharacter = Cast<ALyraCharacter>(NewPawn);
	if (IsValid(NewCharacter)) {
		if (IsValid(NewCharacter) && NewCharacter->GetHealthComponent())
		{
			NewCharacter->GetHealthComponent()->OnDeathStarted.AddDynamic(this, &ThisClass::OnDeathStartedEvent);
			if (ADSTagHandle.IsValid())
			{
				ADSTagHandle.Reset();
			}
			if (GunFireHandle.IsValid())
			{
				GunFireHandle.Reset();
			}
			RegisterBulletAmountHudTagEvent();
		}
	}
}

void UNeonBulletAmountHud::OnDeathStartedEvent(AActor* OwningActor)
{
	if (ADSTagHandle.IsValid())
	{
		ADSTagHandle.Reset();
	}
	if (GunFireHandle.IsValid())
	{
		GunFireHandle.Reset();
	}
	SetAmmoValue(0, 0);
}

void UNeonBulletAmountHud::SetStartPos()
{
	FVector WeaponPos = FVector(0);
	FVector2D ScreenPosition;
	APlayerController* PlayerController = GetOwningPlayer();
	if (!IsValid(PlayerController)) return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(PlayerController->GetPawn());
	if (!IsValid(LC)) return;
	UNeonWeaponStateComponent* WSC = LC->GetWeaponStateComponent();
	if (!IsValid(WSC)) return;
	bool hasPos = WSC->GetCurrentShootWeaponBullet3DUILocation(WeaponPos);
	bool result = PlayerController->ProjectWorldLocationToScreen(WeaponPos, ScreenPosition);
	float scale = UWidgetLayoutLibrary::GetViewportScale(this);
	ScreenPosition = ScreenPosition / scale;
	if (!IsAiming) ScreenPosition = ScreenPosition + ShoulderShotOffset;
	SetRenderTranslation(InitTransform.Translation + ScreenPosition);
}

void UNeonBulletAmountHud::OnWeaponChangedEvent(ULyraWeaponInstance* OldWeaponInstance, ULyraWeaponInstance* NewWeaponInstance)
{
	UNeonShootWeaponInstance* WeaponInstance = Cast<UNeonShootWeaponInstance>(NewWeaponInstance);
	if (!IsValid(WeaponInstance)) return;
	RefreshAmmoValue(WeaponInstance);
}

void UNeonBulletAmountHud::OnWeaponReloadDoneEvent(UNeonShootWeaponInstance* WeaponInstance, int32 LeftBulletNum, int32 SpareBulletNum)
{
	SetAmmoValue(LeftBulletNum, SpareBulletNum);
}

void UNeonBulletAmountHud::OnWeaponShootEvent(UNeonShootWeaponInstance* WeaponInstance)
{
	RefreshAmmoValue(WeaponInstance);
}

void UNeonBulletAmountHud::OnWeaponInstigatorSetEvent(UNeonShootWeaponInstance* WeaponInstance)
{
	RefreshAmmoValue(WeaponInstance);
}

void UNeonBulletAmountHud::OnCharacterWeaponStateComponentInitEvent(ALyraCharacter* Character, UNeonWeaponStateComponent* WeaponStateComponent)
{
	if (!Character->IsLocallyControlled() || !IsValid(WeaponStateComponent)) return;
	RegisterWeaponStateComponentgEvent(WeaponStateComponent);
}

void UNeonBulletAmountHud::RegisterWeaponStateComponentgEvent(UNeonWeaponStateComponent* WeaponStateComponent)
{
	if (!WeaponStateComponent->OnWeaponChanged.IsAlreadyBound(this, &ThisClass::OnWeaponChangedEvent))
	{
		WeaponStateComponent->OnWeaponChanged.AddDynamic(this, &ThisClass::OnWeaponChangedEvent);
	}
	if (!WeaponStateComponent->OnWeaponReloadDone.IsAlreadyBound(this, &ThisClass::OnWeaponReloadDoneEvent))
	{
		WeaponStateComponent->OnWeaponReloadDone.AddDynamic(this, &ThisClass::OnWeaponReloadDoneEvent);
	}
	if (!WeaponStateComponent->OnWeaponShoot.IsAlreadyBound(this, &ThisClass::OnWeaponShootEvent))
	{
		WeaponStateComponent->OnWeaponShoot.AddDynamic(this, &ThisClass::OnWeaponShootEvent);
	}
	if (!WeaponStateComponent->OnWeaponInstigatorSet.IsAlreadyBound(this, &ThisClass::OnWeaponInstigatorSetEvent))
	{
		WeaponStateComponent->OnWeaponInstigatorSet.AddDynamic(this, &ThisClass::OnWeaponInstigatorSetEvent);
	}
}

void UNeonBulletAmountHud::RefreshAmmoValue(UNeonShootWeaponInstance* ShootWeaponInstance)
{
	int32 MagazineAmmo = ShootWeaponInstance->GetLeftBulletNum();
	int32 SpareAmmo = ShootWeaponInstance->GetSpareBulletNum();
	SetAmmoValue(MagazineAmmo, SpareAmmo);
}

void UNeonBulletAmountHud::SetAmmoValue(int32 MagazineAmmoNum, int32 SpareAmmoNum)
{
	int32 MagazineAmmo = MagazineAmmoNum;
	int32 SpareAmmo = SpareAmmoNum;
	//APlayerController* PlayerController = GetOwningPlayer();
	//if (!IsValid(PlayerController)) return;
	//ALyraCharacter* LC = Cast<ALyraCharacter>(PlayerController->GetPawn());
	//if (!IsValid(LC)) return;
	//ULyraHealthComponent* HealthComponent = LC->GetHealthComponent();
	//if (IsValid(HealthComponent) && HealthComponent->IsDeadOrDying())
	//{
	//	MagazineAmmo = 0;
	//	SpareAmmo = 0;
	//}
	if (IsValid(Amount)) Amount->SetCurrentValue(MagazineAmmo);
	if (IsValid(MaxAmount)) MaxAmount->SetCurrentValue(SpareAmmo);
	ChangeSpareAmmoColor(SpareAmmo);
}

void UNeonBulletAmountHud::ChangeSpareAmmoColor(int32 SpareAmmo)
{
	if (!IsValid(MaxAmount)) return;
	if (!IsLow && SpareAmmo <= 0)
	{
		NormalSpareAmmoColor = MaxAmount->GetColorAndOpacity();
		MaxAmount->SetColorAndOpacity(LowSpareAmmoColor);
		IsLow = true;
	}
	if (IsLow && SpareAmmo > 0)
	{
		MaxAmount->SetColorAndOpacity(NormalSpareAmmoColor);
		IsLow = false;
	}
}
