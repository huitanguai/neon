// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonCombatHUDLayout.h"
#include "Layout/Geometry.h"
#include "GameFramework/Actor.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "Character/LyraCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Weapons/NeonWeaponStateComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "LyraLogChannels.h"
#include "Tools/NeonLogSetting.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonCombatHUDLayout)


UNeonCombatHUDLayout::UNeonCombatHUDLayout(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{

}

void UNeonCombatHUDLayout::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	InitTransform = GetRenderTransform();
}

void UNeonCombatHUDLayout::NativeConstruct()
{
	Super::NativeConstruct();
	InitValues();
	APlayerController* PC = Cast<APlayerController>(GetOwningPlayer());
	if (PC)
	{
		PC->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);
		OnPossessedPawnChanged(nullptr, PC->GetPawn());
	}
	else
	{
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("UNeonCombatHUDLayout::NativeConstruct, PlayerController is null!!!"));
	}

}

void UNeonCombatHUDLayout::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!CombatHUDCharacter.IsValid())
	{
		APawn* p = GetOwningPlayer()->GetPawn();
		ALyraCharacter* temp = Cast<ALyraCharacter>(GetOwningPlayer()->GetPawn());
		if (!IsValid(temp)) return;
		CombatHUDCharacter = MakeWeakObjectPtr(temp);
	}
	APlayerCameraManager* CameraManage = GetOwningPlayerCameraManager();
	if (!IsValid(CameraManage)) return;
	USkeletalMeshComponent* SkeletalMeshComponent = CombatHUDCharacter->GetMesh();
	FVector pos = SkeletalMeshComponent->GetBoneLocation(BoneName);
	FVector CharacterPos = CombatHUDCharacter->GetActorLocation();
	if (!HasDiff)
	{	 
		if(!RegisterChangedEvent()) return;
		DiffOffset = pos - CharacterPos;
		NEON_UE_LOG(this, LogNeonBase, Log, TEXT("UNeonCombatHUDLayout, DiffOffset is %s"),*DiffOffset.ToString());
		PreCameraEuler = CameraManage->GetCameraRotation().Euler();
		HasDiff = true;
		return;
	}

	FVector dpos = pos - CharacterPos - DiffOffset;
	if (!CameraAffectData.Contains(CurUseTag))
	{
		return;
	}

	FVector CameraR = CameraManage->GetCameraRotation().RotateVector(FVector(0, 1, 0));
	float diffH = CameraR | dpos;
	FVector CharacterF = CombatHUDCharacter->GetActorRotation().RotateVector(FVector(1, 0, 0));
	float CosineV = FMath::Abs(CameraR | CharacterF);
	FVector2D diff = FVector2D(diffH * (CameraAffectData[CurUseTag].BoneVaryScale.X + CosineV * CameraAffectData[CurUseTag].BoneVaryScaleXAddRValueWithAngle), dpos.Z * CameraAffectData[CurUseTag].BoneVaryScale.Y);
	//GEngine->AddOnScreenDebugMessage(-1, 10, FColor::Red, FString::Printf(TEXT("DiffOffset %s  InitPosition   %s  diff %s CDiff %s"), *DiffOffset.ToString(), *InitTransform.Translation.ToString(), *diff.ToString(), *CDiff.ToString()));


	// 混合处理 切换状态时
	FVector2D BlPos = { 0.f, 0.f };
	FVector2D BlScale = { 0.f, 0.f };
	if (PreUseTag != CurUseTag)
	{
		if (UseTagBlendTime > 0)
		{
			BlPos = FMath::Lerp(CameraAffectData[CurUseTag].OffsetPos, CameraAffectData[PreUseTag].OffsetPos, UseTagBlendTime * UseTagBlendTimeScale);
			BlScale = FMath::Lerp(CameraAffectData[CurUseTag].OffsetScale, CameraAffectData[PreUseTag].OffsetScale, UseTagBlendTime * UseTagBlendTimeScale);
			UseTagBlendTime -= InDeltaTime;
		}
		else
		{
			UseTagBlendTime = -1;
			PreUseTag = CurUseTag;
			BlPos = CameraAffectData[CurUseTag].OffsetPos;
			BlScale = CameraAffectData[CurUseTag].OffsetScale;
		}
	}
	else
	{
		BlPos = CameraAffectData[CurUseTag].OffsetPos;
		BlScale = CameraAffectData[CurUseTag].OffsetScale;
	}

	// 处理摄像机变换率
	FVector CurCameraEuler = CameraManage->GetCameraRotation().Euler();
	FVector DiffCameraEuler = CurCameraEuler - PreCameraEuler;
	PreCameraEuler = CurCameraEuler;
	DiffCameraEuler.Z = DiffCameraEuler.Z - 360.f * FMath::Floor((DiffCameraEuler.Z + 180.f) / 360);
	DiffCameraEuler.Y = DiffCameraEuler.Y - 360.f * FMath::Floor((DiffCameraEuler.Y + 180.f) / 360);

	
	CurDiffCameraEuler = UKismetMathLibrary::VectorSpringInterp(CurDiffCameraEuler, DiffCameraEuler, CameraSpringState,
		CameraAffectData[CurUseTag].Stiffness, CameraAffectData[CurUseTag].CriticalDampingFactor, InDeltaTime, CameraAffectData[CurUseTag].Mass,
		CameraAffectData[CurUseTag].TargetVelocityAmount);

	FVector2D CameraCRPos{ 0.f, 0.f };
	CameraCRPos.X = FMath::Abs(CurDiffCameraEuler.Z) > CameraAffectData[CurUseTag].MovePosCameraCRDeadZone.X ? CurDiffCameraEuler.Z * CameraAffectData[CurUseTag].MovePosCRWithCamera.X : 0.f;
	CameraCRPos.Y = FMath::Abs(CurDiffCameraEuler.Y) > CameraAffectData[CurUseTag].MovePosCameraCRDeadZone.Y ? CurDiffCameraEuler.Y * CameraAffectData[CurUseTag].MovePosCRWithCamera.Y : 0.f;
	CameraCRPos.X = FMath::Clamp(CameraCRPos.X, -CameraAffectData[CurUseTag].MoveMaxPosWithCamera.X, CameraAffectData[CurUseTag].MoveMaxPosWithCamera.X);
	CameraCRPos.Y = FMath::Clamp(CameraCRPos.Y, -CameraAffectData[CurUseTag].MoveMaxPosWithCamera.Y, CameraAffectData[CurUseTag].MoveMaxPosWithCamera.Y);

	float HorizontPerspectiveScale{ 0 };
	float VerticalPerspectiveScale{ 0 };
	HorizontPerspectiveScale = FMath::Abs(CurDiffCameraEuler.Z) > CameraAffectData[CurUseTag].RotatorCameraCRDeadZone.X ? CurDiffCameraEuler.Z * CameraAffectData[CurUseTag].RotatorCRWithCamera.X : 0.f;
	VerticalPerspectiveScale = FMath::Abs(CurDiffCameraEuler.Y) > CameraAffectData[CurUseTag].RotatorCameraCRDeadZone.Y ? CurDiffCameraEuler.Y * CameraAffectData[CurUseTag].RotatorCRWithCamera.Y : 0.f;
	HorizontPerspectiveScale = FMath::Clamp(HorizontPerspectiveScale, -CameraAffectData[CurUseTag].RotatorMaxWithCamera.X, CameraAffectData[CurUseTag].RotatorMaxWithCamera.X);
	VerticalPerspectiveScale = FMath::Clamp(VerticalPerspectiveScale, -CameraAffectData[CurUseTag].RotatorMaxWithCamera.Y, CameraAffectData[CurUseTag].RotatorMaxWithCamera.Y);
	if (FMath::IsNearlyZero(HorizontPerspectiveScale) && FMath::IsNearlyZero(VerticalPerspectiveScale))
	{
		RetainerBox_3DHUD->SetRetainRendering(false);
	}
	else
	{
		RetainerBox_3DHUD->SetRetainRendering(true);
	}

	//int32 ViewportX, ViewportY;
	//GetOwningPlayer()->GetViewportSize(ViewportX, ViewportY);

	UMaterialInstanceDynamic* MID = RetainerBox_3DHUD->GetEffectMaterial();
	if (nullptr != MID)
	{
		MID->SetScalarParameterValue(RetainerParamName_H, HorizontPerspectiveScale);
		MID->SetScalarParameterValue(RetainerParamName_V, VerticalPerspectiveScale);
	}
	//GEngine->AddOnScreenDebugMessage(-1, 10, FColor::Red, FString::Printf(TEXT("xuyongqi DiffCameraEuler: %s  CurDiffCameraEuler:  %s  CameraCRDeadZone: %s, CameraCRPos: %s, HorizontPerspectiveScale: %f, VerticalPerspectiveScale :%f"), *DiffCameraEuler.ToString(), *CurDiffCameraEuler.ToString(), *CameraAffectData[CurUseTag].CameraCRDeadZone.ToString(), *CameraCRPos.ToString(), HorizontPerspectiveScale,VerticalPerspectiveScale ));


	FVector2D CDiff = FVector2D(FMath::Clamp(diff.X, -BoneOffsetRangeMax.X, BoneOffsetRangeMax.X), FMath::Clamp(diff.Y, -BoneOffsetRangeMax.Y, BoneOffsetRangeMax.Y));
	SetRenderTransform(FWidgetTransform(InitTransform.Translation + CDiff + BlPos + CameraCRPos, InitTransform.Scale + BlScale, InitTransform.Shear, InitTransform.Angle));
}

void UNeonCombatHUDLayout::NativeDestruct()
{
	if (!CombatHUDCharacter.IsValid()) return;
	CombatHUDCharacter->GetNeonCharacterState().NeonCharacterStateChange.RemoveDynamic(this, &ThisClass::OnCharacterStateChangeEvent);
}

void UNeonCombatHUDLayout::InitValues()
{
	if (!DefaultCameraUseTag.IsValid())
	{
		DefaultCameraUseTag = CameraAffectData.begin()->Key;// Upgrade UE5.7
	}
	CurUseTag = DefaultCameraUseTag;
	PreUseTag = CurUseTag;
	HasDiff = false;
	YawHasRevertTime = -1;
	UseTagBlendTime = -1;
	UseTagBlendTimeScale = 1;
}

void UNeonCombatHUDLayout::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	if (nullptr != OldPawn)
	{
		UnRegisterChangedEvent(OldPawn);
	}
	if (nullptr != NewPawn && HasDiff)
	{
		InitValues();
	}
}

void UNeonCombatHUDLayout::OnAffectTagChange(const FGameplayTag Tag, int32 IsAdd)
{
	if (IsAdd)
	{
		CurUseTag = Tag;
		UseTagBlendTime = CameraAffectData[Tag].BlendTime;
		UseTagBlendTimeScale = 1 / UseTagBlendTime;
	}
	else
	{
		CurUseTag = DefaultCameraUseTag;
		UseTagBlendTime = CameraAffectData[Tag].BlendTime;
		UseTagBlendTimeScale = 1 / UseTagBlendTime;
	}
}

bool UNeonCombatHUDLayout::RegisterChangedEvent()
{
	if (!CombatHUDCharacter.IsValid()) return false;
	if (!CombatHUDCharacter->GetNeonCharacterState().bStand) return false;
	auto Asc = CombatHUDCharacter->GetAbilitySystemComponent();
	if (!IsValid(Asc)) return false;

	if (CombatHUDCharacter->GetCurrentPlayerIsEmptyHand())
	{
		OnCharacterStateChangeEvent(ENeonCharacterState::EmptyHand, true);
	}
	CombatHUDCharacter->GetNeonCharacterState().NeonCharacterStateChange.AddUniqueDynamic(this, &ThisClass::OnCharacterStateChangeEvent);
	for (auto& i : CameraAffectData)
	{
		TagHandles.Add(i.Key, Asc->RegisterGameplayTagEvent(i.Key, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::OnAffectTagChange));
	}
	return true;
}

void UNeonCombatHUDLayout::UnRegisterChangedEvent(APawn* Pawn)
{
	if (nullptr == Pawn) return;
	ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Pawn);
	if (nullptr == LyraCharacter) return;
	auto Asc = LyraCharacter->GetAbilitySystemComponent();
	if (!IsValid(Asc)) return;

	LyraCharacter->GetNeonCharacterState().NeonCharacterStateChange.RemoveDynamic(this, &ThisClass::OnCharacterStateChangeEvent);
	for (auto i: TagHandles)
	{
		Asc->UnregisterGameplayTagEvent(i.Value, i.Key, EGameplayTagEventType::NewOrRemoved);
	}

	TagHandles.Reset();
}


//void UNeonCombatHUDLayout::OnCharacterStateChangeEvent(ENeonCharacterState State, bool bValue)
//{
//	if (ENeonCharacterState::EmptyHand != State) return;
//	
//}

