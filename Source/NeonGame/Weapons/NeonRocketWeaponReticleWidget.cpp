#include "NeonRocketWeaponReticleWidget.h"

#include "DataRegistrySubsystem.h"
#include "NeonRocketDataAsset.h"
#include "NeonShootWeaponInstance.h"
#include "NeonWeaponStateComponent.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CapsuleComponent.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Equipment/Projectile/Data/ProjectileData.h"
#include "Kismet/GameplayStatics.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

void UNeonRocketWeaponReticleWidget::CalculateRulerLineAngle()
{
	if(!ShootWeaponInstance.Get()){
		return;
	}
	UNeonRocketDataAsset* ShootWeaponDataAsset = Cast<UNeonRocketDataAsset>(ShootWeaponInstance.Get()->GetWeaponData());

	if (!RulerLineVerticaBox)
	{
		return;
	}

	if (!WeaponStateComponent.Get())
	{
		return;
	}
	ANeonCharacterBase* CharacterBase = Cast<ANeonCharacterBase>(WeaponStateComponent->GetOwner());
	if (!IsValid(CharacterBase))
	{
		return;
	}
	
	UCapsuleComponent* Cap = CharacterBase->GetCapsuleComponent();
	if (!Cap)
	{
		return;
	}
	const FProjectileData* ProjectileData = UDataRegistrySubsystem::Get()->GetCachedItem<FProjectileData>(ShootWeaponDataAsset->GrenadeRegistryID);

	if (ProjectileData->ThrowSpeed <= 0)
	{
		return;
	}
	//计算baseRange
	const float Height = Cap->GetScaledCapsuleHalfHeight() * 2.f - Cap->GetScaledCapsuleRadius(); // 你这个起点高度(相对地面Z=0)
	const float Vel = ProjectileData->ThrowSpeed;

	const float g = GetWorld()->GetGravityZ()*ProjectileData->GravityScale; 
	if (Vel <= 0.f || g >= 0.f || Height <= 0.f) return;

	const float t = FMath::Sqrt(2.f * Height / -g);
	BaseRange = Vel * t;


	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	int32 W, H;
	PC->GetViewportSize(W, H);
	if (!PC->PlayerCameraManager)
	{
		return;
	}
	float FovH = PC->PlayerCameraManager->GetFOVAngle(); // 度，通常是水平FOV
	if (H==0)
	{
		return;
	}
	float Aspect = W / H;

	// 垂直FOV
	float FovVRad = 2.f * FMath::Atan( FMath::Tan(FMath::DegreesToRadians(FovH)*0.5f) / Aspect );

	
	for (float AddRange : RulerLineAddRange)
	{
		FVector StartLocation = FVector(0, 0, Height);
		FVector TargetLocation = FVector(BaseRange + AddRange, 0, 0);

		float PitchAngle = 0.f;


		UNeonBlueprintFunctionLibrary::CalculateProjectileAngle(StartLocation, TargetLocation,
		                                                        ProjectileData->ThrowSpeed, false,
		                                                        PitchAngle, -g);
		UE_LOG(LogTemp, Warning, TEXT("RulerLineAngle: %f"), PitchAngle);



		float PitchRad = FMath::DegreesToRadians(PitchAngle);

		// 像素偏移（从中心到UI的距离）
		if (FMath::Tan(FovVRad * 0.5f) == 0)
		{
			return;
		}
		float DeltaY = (H * 0.5f) * FMath::Tan(PitchRad) / FMath::Tan(FovVRad * 0.5f);
		float DPIScale = UWidgetLayoutLibrary::GetViewportScale(this);
		
		// 取 widget 高度（像素/DIP 都可以，但要统一）
		float PaddingTop = DeltaY * DPIScale;
		if (!RulerLinePreAddPaddingTop.IsEmpty())
		{
			PaddingTop -= RulerLinePreAddPaddingTop.Last();
			RulerLinePreAddPaddingTop.Add(PaddingTop);
		}else
		{
			RulerLinePreAddPaddingTop.Add(PaddingTop);
		}
	}

	//
	
	for (int32 i = 0; i < RulerLinePreAddPaddingTop.Num(); i++)
	{
		if (!RulerLineVerticaBox->GetSlots().IsValidIndex(i + 1))
		{
			break;
		}
		if (auto* RulerLine = Cast<UVerticalBoxSlot>(RulerLineVerticaBox->GetSlots()[i + 1]))
		{
			FMargin P = RulerLine->GetPadding();
			P.Top = RulerLinePreAddPaddingTop[i];
			RulerLine->SetPadding(P);
		}
	}
}

void UNeonRocketWeaponReticleWidget::NativeConstruct()
{
	Super::NativeConstruct();
	CalculateRulerLineAngle();
}

