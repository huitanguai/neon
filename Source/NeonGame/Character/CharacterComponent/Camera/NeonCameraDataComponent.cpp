// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonCameraDataComponent.h"
#include "AbilitySystemComponent.h"
#include "NeonCameraData.h"
#include "AbilitySystem/Attributes/LyraHealthSet.h"
#include "Base/Components/NeonCharacterMovementComponentBase.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Camera/CameraManager/NeonCameraMode.h"
#include "Camera/CameraManager/NeonPlayerCameraManager.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Equipment/LyraEquipmentManagerComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UObjectIterator.h"
#include "Weapons/LyraWeaponInstance.h"
#include "Weapons/NeonShootWeaponDataAsset.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "Tools/NeonLogSetting.h"

FAutoConsoleCommand* UNeonCameraDataComponent::DebugGridCommand = nullptr;

UNeonCameraDataComponent::UNeonCameraDataComponent() : CurrentCameraData(nullptr)
{
	PrimaryComponentTick.bCanEverTick = true;
	bShowDebugGrid = false;
}

void UNeonCameraDataComponent::BeginPlay()
{
	Super::BeginPlay();
	OwnerCharacter = Cast<ALyraCharacter>(GetOwner());
	if (!DebugGridCommand)
	{
		DebugGridCommand = new FAutoConsoleCommand(
			TEXT("Camera.DebugGrid"),
			TEXT("Toggle camera debug grid overlay"),
			FConsoleCommandWithWorldDelegate::CreateLambda([](const UWorld* World)
			{
				if (World)
				{
					for (TObjectIterator<UNeonCameraDataComponent> It; It; ++It)
					{
						if (It->GetWorld() == World)
						{
							It->bShowDebugGrid = !It->bShowDebugGrid;
						}
					}
				}
			})
		);
	}

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (AHUD* HUD = PC->GetHUD())
		{
			OnDrawDebugDelegateHandle = HUD->OnHUDPostRender.AddUObject(this, &UNeonCameraDataComponent::DrawDebugGrid);
		}
	}

	if (OwnerCharacter)
	{
		if (OwnerCharacter)
		{
			if (auto HitReactionComponent = OwnerCharacter->FindComponentByClass<UHitReactionComponent>())
			{
				if (OwnerCharacter->IsLocallyControlled() || OwnerCharacter->GetNetMode() == NM_Standalone)
				{
					HitReactionComponent->OnDamageEventReceived.AddUniqueDynamic(this, &UNeonCameraDataComponent::OnDamageReceived);
				}
			}
		}
	}
}

void UNeonCameraDataComponent::UpdateCameraState()
{
	UNeonWeaponDataAsset* WeaponDataAsset = GetActiveWeaponData();
	if (!WeaponDataAsset || !OwnerCharacter)
	{
		return;
	}

	UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	// 移除上一帧的Tag
	if (CurrentActiveCameraTag.IsValid())
	{
		ASC->RemoveLooseGameplayTag(CurrentActiveCameraTag);
		CurrentActiveCameraTag = FGameplayTag();
	}

	bool bIsAiming = OwnerCharacter->GetNeonCharacterState().HasState(ENeonCharacterState::GunADS);
	if (!bIsAiming)
	{
		return; // 不在瞄准状态，不需要添加任何Tag
	}

	// 在瞄准状态下，检查所有特殊状态
	for (const FCameraTagMapping& Mapping : WeaponDataAsset->CameraTagMappings)
	{
		if (OwnerCharacter->GetNeonCharacterState().HasState(Mapping.State))
		{
			if (Mapping.AimingCameraTag.IsValid())
			{
				CurrentActiveCameraTag = Mapping.AimingCameraTag;
				ASC->AddLooseGameplayTag(CurrentActiveCameraTag);
				return;
			}
		}
	}

	// 如果没有特殊状态，使用默认瞄准相机Tag
	if (WeaponDataAsset->DefaultAimingCameraTag.IsValid())
	{
		CurrentActiveCameraTag = WeaponDataAsset->DefaultAimingCameraTag;
		ASC->AddLooseGameplayTag(CurrentActiveCameraTag);
	}
}

void UNeonCameraDataComponent::OnDamageReceived(const FRepDamageInfo& DamageInfo)
{
	if (!HitConfig || !GetWorld() || !GetWorld()->GetFirstPlayerController())
	{
		return;
	}

	float AbsDamage = FMath::Abs(DamageInfo.GetDamage());
	if (AbsDamage <= 0.f)
	{
		return;
	}

	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();

	FNeonHitFilter HitFilter;
	HitFilter.HitDirection = CalculateHitDirection(DamageInfo.GetHitLocation());
	HitFilter.DamageTag = FGameplayTagContainer(DamageInfo.GetDamageTypeTag());

	FNeonHitOutputFilter OutFilter;

	TSubclassOf<UCameraShakeBase> CameraShakeClass = EvaluateCameraShakeFromHitFilter(
		HitConfig->CameraShakeChooser,
		HitFilter,
		OutFilter);

	if (CameraShakeClass)
	{
		PlayerController->ClientStartCameraShake(
			CameraShakeClass
		);
	}
}

TSubclassOf<UCameraShakeBase> UNeonCameraDataComponent::EvaluateCameraShakeFromHitFilter(
	const UChooserTable* InCameraShakeChooser,
	FNeonHitFilter& InHitFilter,
	FNeonHitOutputFilter& InOutFilter)
{
	if (!InCameraShakeChooser)
	{
		return nullptr;
	}

	FChooserEvaluationContext EvaluationContext;
	EvaluationContext.AddStructParam(InHitFilter);
	EvaluationContext.AddStructParam(InOutFilter);

	TSubclassOf<UCameraShakeBase> Result = nullptr;
	UChooserTable::EvaluateChooser(EvaluationContext, InCameraShakeChooser,
	                               FObjectChooserBase::FObjectChooserIteratorCallback::CreateLambda(
		                               [&Result](UObject* InResult)
		                               {
			                               if (UClass* ClassResult = Cast<UClass>(InResult))
			                               {
				                               if (ClassResult->IsChildOf(UCameraShakeBase::StaticClass()))
				                               {
					                               Result = ClassResult;
					                               return FObjectChooserBase::EIteratorStatus::Stop;
				                               }
			                               }
			                               return FObjectChooserBase::EIteratorStatus::Continue;
		                               }));

	return Result;
}

void UNeonCameraDataComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	if (HealthSet)
	{
		HealthSet->OnHealthChanged.RemoveAll(this);
	}
	if (OwnerCharacter)
	{
		OwnerCharacter->MovementModeChangedDelegate.RemoveAll(this);
	}
}

void UNeonCameraDataComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                             FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!OwnerCharacter || !OwnerCharacter->IsLocallyControlled())
	{
		return;
	}
	UpdateCameraState();
}

UNeonWeaponDataAsset* UNeonCameraDataComponent::GetActiveWeaponData() const
{
	if (OwnerCharacter)
	{
		if (ULyraEquipmentManagerComponent* EquipmentManagerComponent = OwnerCharacter->GetEquipmentManagerComponent())
		{
			ULyraWeaponInstance* WeaponInstance = Cast<ULyraWeaponInstance>(EquipmentManagerComponent->GetMainHandActiveEquipmentInstance());
			if (!WeaponInstance)
			{
				NEON_UE_LOG(this, LogNeonCamera, Verbose, TEXT("GetActiveWeaponData: WeaponInstance is null"));
				return nullptr;
			}
			return WeaponInstance->GetWeaponData();
		}
	}
	return nullptr;
}

TSubclassOf<UNeonCameraMode> UNeonCameraDataComponent::FindCameraModeForState()
{
	if (!CameraStateData || !CameraStateTable)
	{
		return nullptr;
	}

	if (OwnerCharacter)
	{
		if (auto Asc = OwnerCharacter->GetAbilitySystemComponent())
		{
			FName NewCameraID = CameraStateData->FindCameraModeForState(Asc);
			if (NewCameraID != NAME_None)
			{
				TArray<FName> RowNames = CameraStateTable->GetRowNames();
				for (const FName& RowName : RowNames)
				{
					if (FNeonCameraData* CameraData = CameraStateTable->FindRow<FNeonCameraData>(RowName, TEXT("")))
					{
						if (CameraData->CameraID == NewCameraID)
						{
							if (CurrentCameraMode != CameraData->CameraInstance)
							{
								CurrentCameraMode = CameraData->CameraInstance;
								CurrentCameraData = CameraData;
								if (APlayerController* PC = OwnerCharacter->GetController<APlayerController>())
								{
									if (ANeonPlayerCameraManager* CamManager = Cast<ANeonPlayerCameraManager>(
										PC->PlayerCameraManager))
									{
										CamManager->UpdateCameraModeDataForClass(
											CameraData->CameraInstance,
											OwnerCharacter,
											CameraData
										);
									}
								}
							}
							return CurrentCameraMode;
						}
					}
				}
			}
		}
	}
	return nullptr;
}

EHeroHitDirection UNeonCameraDataComponent::CalculateHitDirection(const FVector& HitLocation)
{
	if (!OwnerCharacter || HitLocation.IsNearlyZero())
	{
		return EHeroHitDirection::Front;
	}

	FVector CharacterLocation = OwnerCharacter->GetActorLocation();
	FRotator CharacterRotation = OwnerCharacter->GetActorRotation();

	FVector DirectionVector = (HitLocation - CharacterLocation).GetSafeNormal();
	FVector LocalHitDirection = CharacterRotation.UnrotateVector(DirectionVector);

	// 计算与前方向的夹角（弧度）
	float Angle = FMath::Atan2(LocalHitDirection.Y, LocalHitDirection.X);
	// 将弧度转换为度数
	float Degrees = FMath::RadiansToDegrees(Angle);
	// 确保角度在 0-360 范围内
	if (Degrees < 0)
	{
		Degrees += 360.0f;
	}

	// 将360度分成8个45度的扇区
	// 前方以0度为中心，±22.5度为范围
	if (Degrees >= 337.5f || Degrees < 22.5f)
	{
		return EHeroHitDirection::Front;
	}
	else if (Degrees >= 22.5f && Degrees < 67.5f)
	{
		return EHeroHitDirection::FrontRight;
	}
	else if (Degrees >= 67.5f && Degrees < 112.5f)
	{
		return EHeroHitDirection::Right;
	}
	else if (Degrees >= 112.5f && Degrees < 157.5f)
	{
		return EHeroHitDirection::BackRight;
	}
	else if (Degrees >= 157.5f && Degrees < 202.5f)
	{
		return EHeroHitDirection::Back;
	}
	else if (Degrees >= 202.5f && Degrees < 247.5f)
	{
		return EHeroHitDirection::BackLeft;
	}
	else if (Degrees >= 247.5f && Degrees < 292.5f)
	{
		return EHeroHitDirection::Left;
	}
	else // Degrees >= 292.5f && Degrees < 337.5f
	{
		return EHeroHitDirection::FrontLeft;
	}
}


void UNeonCameraDataComponent::DrawDebugGrid(AHUD* HUD, UCanvas* Canvas) const
{
	if (!bShowDebugGrid || !Canvas)
	{
		return;
	}

	float ViewportWidth = Canvas->SizeX;
	float ViewportHeight = Canvas->SizeY;

	const float CellWidth = ViewportWidth / 3.0f;
	const float CellHeight = ViewportHeight / 3.0f;

	for (int32 i = 1; i < 3; ++i)
	{
		HUD->DrawLine(
			0.0f,
			i * CellHeight,
			ViewportWidth,
			i * CellHeight,
			FLinearColor::Red,
			2.0f
		);

		HUD->DrawLine(
			i * CellWidth,
			0.0f,
			i * CellWidth,
			ViewportHeight,
			FLinearColor::Red,
			2.0f
		);
	}
}
