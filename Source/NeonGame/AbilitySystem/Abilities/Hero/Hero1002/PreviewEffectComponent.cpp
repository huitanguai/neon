// Copyright NeonGame

#include "AbilitySystem/Abilities/Hero/Hero1002/PreviewEffectComponent.h"

#include "AkGameplayStatics.h"
#include "Components/SkinnedMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Base/Character/NeonCharacterBase.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"
#include "Components/SplineComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/GameplayStaticsTypes.h"

UPreviewEffectComponent::UPreviewEffectComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	// Make niagara update accurate
	SetTickGroup(ETickingGroup::TG_PostUpdateWork);
	SetIsReplicatedByDefault(true);
}

void UPreviewEffectComponent::SetPreviewParams(const FNeonAbilityPreviewParams& Params)
{
	CurrentParams = Params;
	BuildHandles();
}

bool UPreviewEffectComponent::StartPreview(const FNeonAbilityPreviewParams& Params)
{
	if (bIsInUse || !GetOwner())
	{
		return false;
	}

	// 删除之前的Preview
	CleanupPreviewLocal();

	SetPreviewParams(Params);

	FHitResult AimHit;
	bIsPreviewLocationValid = UPreviewBlueprintLibrary::ResolvePreviewAimHitResult(GetOwner(), Params, AimHit);

	// Always tick while active to refresh aim/rotation.
	SetComponentTickEnabled(true);

	const FHitResult SpawnHit = bIsPreviewLocationValid ? AimHit : FHitResult();
	SpawnPreviewAt(SpawnHit);

	bSpawnedLocally = true;
	bReplicatedPreviewActive = CurrentParams.bReplicatePreview;

	if (CurrentParams.bReplicatePreview)
	{
		if (GetOwner()->HasAuthority())
		{
			MulticastSpawnPreview(CurrentParams, SpawnHit);
		}
		else
		{
			ServerStartPreview(CurrentParams, SpawnHit);
		}
	}

	return true;
}

bool UPreviewEffectComponent::StartPreviewFromPreset(const UPreviewEffectPreset* Preset)
{
	FNeonAbilityPreviewParams ResolvedParams;
	if (!UPreviewBlueprintLibrary::BuildPreviewParamsFromPreset(Preset, ResolvedParams))
	{
		return false;
	}

	return StartPreview(ResolvedParams);
}

void UPreviewEffectComponent::SpawnPreviewAt(FHitResult AimHitResult)
{
	if (!GetWorld())
	{
		return;
	}

	if (ActiveHandles.Num() == 0)
	{
		BuildHandles();
	}

	DispatchSpawn(AimHitResult);

	if (CurrentParams.PreviewSound && GetOwner())
	{
		PreviewSoundPlayingId = UAkGameplayStatics::PostEvent(CurrentParams.PreviewSound, GetOwner(), 0, FOnAkPostEventCallback(), true);
	}

	const EPreviewVisualFlags Flags = static_cast<EPreviewVisualFlags>(CurrentParams.VisualFlags);
	bIsInUse = ActiveHandles.Num() > 0 || Flags != EPreviewVisualFlags::None;
}

void UPreviewEffectComponent::UpdatePreviewTransform(FHitResult AimHitResult)
{
	if (ActiveHandles.Num() == 0)
	{
		BuildHandles();
	}

	if (ActiveHandles.Num() == 0)
	{
		return;
	}

	DispatchUpdate(AimHitResult);
}

void UPreviewEffectComponent::StopPreviewTick()
{
	SetComponentTickEnabled(false);
}

void UPreviewEffectComponent::CleanupPreview()
{
	if (bReplicatedPreviewActive)
	{
		if (GetOwner() && GetOwner()->HasAuthority())
		{
			MulticastCleanupPreview();
		}
		else
		{
			ServerStopPreview();
		}
	}

	CleanupPreviewLocal();
}

void UPreviewEffectComponent::CleanupPreviewLocal()
{
	StopPreviewTick();

	CleanupFinishEffect();

	const FVector FinishLocation = bHasLastAimLocation ? LastAimLocation : FVector::ZeroVector;
	for (const TSharedPtr<IPreviewHandle>& Handle : ActiveHandles)
	{
		if (Handle.IsValid())
		{
			Handle->OnCleanup(*this, FinishLocation);
		}
	}

	if (PreviewSoundPlayingId != INDEX_NONE)
	{
		UNeonBlueprintFunctionLibrary::StopSoundEvent(PreviewSoundPlayingId);
		PreviewSoundPlayingId = INDEX_NONE;
	}

	bIsInUse = false;
	bReplicatedPreviewActive = false;
	bHasLastAimLocation = false;
	bIsPreviewLocationValid = false;
	ClearHandles();

	bSpawnedLocally = false;
}

bool UPreviewEffectComponent::GetLastValidAimLocation(FVector& OutAimLocation) const
{
	if (!bHasLastAimLocation || !bIsPreviewLocationValid)
	{
		return false;
	}

	OutAimLocation = LastAimLocation;
	return true;
}

UPreviewEffectComponent* UPreviewEffectComponent::GetOrCreatePreviewEffectComponent(AActor* OwnerActor, bool bReplicatePreview)
{
	if (!OwnerActor)
	{
		return nullptr;
	}

	if (UPreviewEffectComponent* Existing = OwnerActor->FindComponentByClass<UPreviewEffectComponent>())
	{
		return Existing;
	}

	UPreviewEffectComponent* NewComp = NewObject<UPreviewEffectComponent>(OwnerActor, TEXT("PreviewEffectComponent"));
	if (NewComp)
	{
		NewComp->SetIsReplicated(bReplicatePreview);
		NewComp->RegisterComponent();
	}
	return NewComp;
}

void UPreviewEffectComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsInUse || !GetOwner())
	{
		return;
	}

	if (ActiveHandles.Num() == 0)
	{
		BuildHandles();
	}

	FHitResult AimHit;
	const bool bIsLocationValid = UPreviewBlueprintLibrary::ResolvePreviewAimHitResult(GetOwner(), CurrentParams, AimHit);
	bIsPreviewLocationValid = bIsLocationValid;
	UpdatePreviewTransform(bIsLocationValid ? AimHit : FHitResult());
}

void UPreviewEffectComponent::ServerStartPreview_Implementation(const FNeonAbilityPreviewParams& Params, FHitResult AimHit)
{
	MulticastSpawnPreview(Params, AimHit);
}

void UPreviewEffectComponent::ServerStopPreview_Implementation()
{
	MulticastCleanupPreview();
}

void UPreviewEffectComponent::MulticastSpawnPreview_Implementation(const FNeonAbilityPreviewParams& Params, FHitResult AimHit)
{
	if (!GetOwner() || GetOwner()->HasAuthority())
	{
		return;
	}

	// If this owner already spawned locally, just mark replicated active to allow cleanup symmetry.
	if (bSpawnedLocally && GetOwner()->GetLocalRole() != ROLE_SimulatedProxy)
	{
		bReplicatedPreviewActive = true;
		return;
	}

	FVector ResolvedAvatarLocation = GetOwner()->GetActorLocation();
	UPreviewBlueprintLibrary::ResolvePreviewStartLocation(GetOwner(), Params.PreviewStartSocket, Params.PreviewOffset, ResolvedAvatarLocation);

	SetPreviewParams(Params);

	bIsPreviewLocationValid = AimHit.IsValidBlockingHit() || !ResolvePreviewHitLocation(AimHit).IsNearlyZero();
	SpawnPreviewAt(bIsPreviewLocationValid ? AimHit : FHitResult());
	bReplicatedPreviewActive = true;
	const EPreviewVisualFlags Flags = static_cast<EPreviewVisualFlags>(CurrentParams.VisualFlags);
	bIsInUse = ActiveHandles.Num() > 0 || EnumHasAnyFlags(Flags, EPreviewVisualFlags::Path);
	SetComponentTickEnabled(bIsInUse);
	if (EnumHasAnyFlags(Flags, EPreviewVisualFlags::Beam) && CurrentParams.BeamParams.BeamEndParameterName.IsNone())
	{
		// For beam mode without parameter name, at least rotate toward aim.
		UpdatePreviewTransform(AimHit);
	}
	bSpawnedLocally = false;
}

void UPreviewEffectComponent::MulticastCleanupPreview_Implementation()
{
	CleanupPreviewLocal();
}

void UPreviewEffectComponent::CleanupFinishEffect()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FinishEffectTimerHandle);
	}

	if (FinishEffectComponent.IsValid())
	{
		FinishEffectComponent->Deactivate();
		FinishEffectComponent->DestroyComponent();
		FinishEffectComponent.Reset();
	}
}

void UPreviewEffectComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UPreviewEffectComponent, CurrentParams);
}

void UPreviewEffectComponent::BuildHandles()
{
	ClearHandles();
	BuildPreviewHandleList(CurrentParams, ActiveHandles);
}

void UPreviewEffectComponent::ClearHandles()
{
	ActiveHandles.Reset();
}

void UPreviewEffectComponent::DispatchSpawn(const FHitResult& AimHitResult)
{
	FPreviewUpdateContext UpdateContext{ *this, CurrentParams };
	UpdateContext.AimHit = AimHitResult;
	UpdateContext.bIsLocationValid = bIsPreviewLocationValid;

	for (const TSharedPtr<IPreviewHandle>& Handle : ActiveHandles)
	{
		if (!Handle.IsValid())
		{
			continue;
		}

		Handle->OnSpawn(UpdateContext);
	}

	const FVector ResolvedLocation = ResolvePreviewHitLocation(UpdateContext.AimHit);
	if (UpdateContext.bIsLocationValid && (UpdateContext.AimHit.IsValidBlockingHit() || !ResolvedLocation.IsNearlyZero()))
	{
		LastAimLocation = ResolvedLocation;
		bHasLastAimLocation = true;
	}
}

void UPreviewEffectComponent::DispatchUpdate(FHitResult AimHitResult)
{
	const FVector AvatarLocation = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	FPreviewUpdateContext UpdateContext{ *this, CurrentParams, AvatarLocation };
	UpdateContext.AimHit = AimHitResult;
	UpdateContext.bIsLocationValid = bIsPreviewLocationValid;

	for (const TSharedPtr<IPreviewHandle>& Handle : ActiveHandles)
	{
		if (!Handle.IsValid())
		{
			continue;
		}

		Handle->OnUpdate(UpdateContext);
	}

	const FVector ResolvedLocation = ResolvePreviewHitLocation(UpdateContext.AimHit);
	if (UpdateContext.bIsLocationValid && (UpdateContext.AimHit.IsValidBlockingHit() || !ResolvedLocation.IsNearlyZero()))
	{
		LastAimLocation = ResolvedLocation;
		bHasLastAimLocation = true;
	}
}

// Shared preview helpers for conditional release abilities.

#include "AbilitySystem/Abilities/Hero/Hero1002/NeonAbilityPreviewTypes.h"
#include "NavigationSystem.h"

UPreviewEffectComponent* UPreviewBlueprintLibrary::StartConditionalPreview(AActor* AvatarActor, const FNeonAbilityPreviewParams& Params)
{
	if (!AvatarActor)
	{
		return nullptr;
	}

	UPreviewEffectComponent* PreviewComp = UPreviewEffectComponent::GetOrCreatePreviewEffectComponent(AvatarActor, Params.bReplicatePreview);
	if (!PreviewComp)
	{
		return nullptr;
	}

	if (PreviewComp->StartPreview(Params))
	{
		return PreviewComp;
	}

	return nullptr;
}

UPreviewEffectComponent* UPreviewBlueprintLibrary::StartConditionalPreviewWithPreset(AActor* AvatarActor, const UPreviewEffectPreset* Preset)
{
	FNeonAbilityPreviewParams Params;
	if (!BuildPreviewParamsFromPreset(Preset, Params))
	{
		return nullptr;
	}

	return StartConditionalPreview(AvatarActor, Params);
}

bool UPreviewBlueprintLibrary::ResolvePreviewAimHitResult(AActor* AvatarActor, const FNeonAbilityPreviewParams& Params, FHitResult& OutHit)
{
	if (!AvatarActor)
	{
		return false;
	}

	ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(AvatarActor);
	if (!Character)
	{
		return false;
	}

	UWorld* World = AvatarActor->GetWorld();
	if (!World)
	{
		return false;
	}

	const float MaxDistance = Params.MaxDistance > 0.f
		? Params.MaxDistance
		: 10000.f;

	FVector StartLocation = AvatarActor->GetActorLocation();
	ResolvePreviewStartLocation(AvatarActor, Params.PreviewStartSocket, Params.PreviewOffset, StartLocation);

	// Owners use camera forward, simulated proxies use replicated control rotation.
	FVector AimDirection = FVector::ZeroVector;
	if (Character->IsLocallyControlled())
	{
		if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
		{
			if (PC->PlayerCameraManager)
			{
				AimDirection = PC->PlayerCameraManager->GetCameraRotation().Vector();
				StartLocation = PC->PlayerCameraManager->GetCameraLocation();
			}
		}
	}
	else
	{
		AimDirection = Character->GetLookingRotation().Vector();
	}

	if (AimDirection.IsNearlyZero())
	{
		return false;
	}

	const FVector TraceEnd = StartLocation + AimDirection * MaxDistance;
	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(PreviewAim), false, AvatarActor);
	TraceParams.bReturnPhysicalMaterial = false;
	TraceParams.bTraceComplex = false;

	OutHit = FHitResult();
	if (!World->LineTraceSingleByChannel(OutHit, StartLocation, TraceEnd, ECC_Camera, TraceParams))
	{
		if (!Params.PreviewPlacementConfig.bAllowGroundFallback)
		{
			return false;
		}

		const FVector GroundStart = TraceEnd + FVector(0.f, 0.f, 5.f);
		const FVector GroundEnd = TraceEnd - FVector(0.f, 0.f, MaxDistance);
		FCollisionQueryParams GroundParams(SCENE_QUERY_STAT(PreviewAimGround), false, AvatarActor);

		FHitResult GroundHit;
		if (!World->LineTraceSingleByChannel(GroundHit, GroundStart, GroundEnd, ECC_Visibility, GroundParams))
		{
			return false;
		}

		OutHit = GroundHit;
	}

	OutHit.Location = OutHit.ImpactPoint;

	const EPreviewVisualFlags Flags = static_cast<EPreviewVisualFlags>(Params.VisualFlags);
	const bool bShouldValidatePlacement = Params.bValidatePreviewLocation && !EnumHasAnyFlags(Flags, EPreviewVisualFlags::Path);
	if (!bShouldValidatePlacement)
	{
		return true;
	}

	FVector AdjustedLocation = OutHit.ImpactPoint;
	if (!TryFindStandableLocation(World, AvatarActor, OutHit, Params.PreviewPlacementConfig, AdjustedLocation))
	{
		return false;
	}

	if (!HasCeilingClearance(World, AvatarActor, AdjustedLocation, Params.PreviewPlacementConfig.PreviewCeilingClearance))
	{
		return false;
	}

	if (!TryProjectToNavigation(World, Params.PreviewPlacementConfig, AdjustedLocation))
	{
		return false;
	}

	OutHit.Location = AdjustedLocation;
	OutHit.ImpactPoint = AdjustedLocation;
	return true;
}

bool UPreviewBlueprintLibrary::BuildPreviewParamsFromPreset(const UPreviewEffectPreset* Preset, FNeonAbilityPreviewParams& OutParams)
{
	return ResolvePreset(Preset, OutParams);
}

bool UPreviewBlueprintLibrary::ResolvePreset(const UPreviewEffectPreset* Preset, FNeonAbilityPreviewParams& OutParams)
{
	if (!Preset)
	{
		return false;
	}

	OutParams = Preset->PreviewParams;
	return true;
}

bool UPreviewBlueprintLibrary::IsWithinMaxDistance(const AActor* AvatarActor, const FVector& Location, float MaxDistance)
{
	if (!AvatarActor)
	{
		return false;
	}

	return FVector::DistSquared(AvatarActor->GetActorLocation(), Location) <= FMath::Square(MaxDistance);
}

bool UPreviewBlueprintLibrary::HasCeilingClearance(UWorld* World, const AActor* AvatarActor, const FVector& Location, float Clearance)
{
	if (Clearance <= 0.f || !World)
	{
		return true;
	}

	constexpr float ClearanceStartOffset = 1.f;
	if (Clearance <= ClearanceStartOffset)
	{
		return true;
	}

	// Offset upward to avoid an immediate ground hit when starting on a surface.
	const FVector UpStart = Location + FVector(0.f, 0.f, ClearanceStartOffset);
	const FVector UpEnd = UpStart + FVector(0.f, 0.f, Clearance - ClearanceStartOffset);
	FCollisionQueryParams CeilingParams(SCENE_QUERY_STAT(PreviewCeiling), false, AvatarActor);
	FHitResult CeilingHit;
	return !World->LineTraceSingleByChannel(CeilingHit, UpStart, UpEnd, ECC_Visibility, CeilingParams);
}

bool UPreviewBlueprintLibrary::TryFindStandableLocation(UWorld* World, const AActor* AvatarActor, const FHitResult& AimHit, const FNeonAbilityPreviewConfig& Config, FVector& OutLocation)
{
	if (!Config.bRequireStandableSurface || !World)
	{
		return true;
	}

	const FVector InitialNormal = AimHit.ImpactNormal.GetSafeNormal();
	const float CosMaxSlope = FMath::Cos(FMath::DegreesToRadians(Config.MaxSlopeDegrees));
	const float InitialUpDot = FVector::DotProduct(InitialNormal, FVector::UpVector);
	const bool bInitialNormalWithinSlope = AimHit.IsValidBlockingHit() && InitialUpDot >= CosMaxSlope;

	FHitResult GroundHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PreviewPlacementGround), false, AvatarActor);
	bool bHasGroundHit = false;

	if (bInitialNormalWithinSlope)
	{
		GroundHit = AimHit;
		bHasGroundHit = true;
	}
	else
	{
		if (Config.MaxGroundProjectionDistance <= 0.f)
		{
			return false;
		}

		const FVector WallOffset = InitialNormal.IsNearlyZero() ? FVector::ZeroVector : InitialNormal * (Config.CapsuleCollisionRadius + 1);
		const FVector TraceStart = OutLocation + WallOffset;
		const FVector TraceEnd = TraceStart - FVector(0.f, 0.f, Config.MaxGroundProjectionDistance);
		if (World->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_Visibility, Params))
		{
			const float GroundUpDot = FVector::DotProduct(GroundHit.ImpactNormal.GetSafeNormal(), FVector::UpVector);
			if (GroundUpDot >= CosMaxSlope)
			{
				bHasGroundHit = true;
			}
		}
	}

	if (!bHasGroundHit)
	{
		return false;
	}

	if (!bInitialNormalWithinSlope && Config.MaxGroundProjectionDistance > 0.f && FVector::Dist(OutLocation, GroundHit.ImpactPoint) > Config.MaxGroundProjectionDistance)
	{
		return false;
	}

	OutLocation = GroundHit.ImpactPoint;

	if (Config.CapsuleCollisionRadius > 0.f && Config.CapsuleCollisionHalfHeight > 0.f)
	{
		const FCollisionShape CapsuleShape = FCollisionShape::MakeCapsule(Config.CapsuleCollisionRadius, Config.CapsuleCollisionHalfHeight);
		FCollisionQueryParams CapsuleParams(SCENE_QUERY_STAT(PreviewPlacementCapsule), false, AvatarActor);
		const FVector CapsuleCenter = OutLocation + FVector(0.f, 0.f, Config.CapsuleCollisionHalfHeight + 1.f);

		FHitResult CapsuleHit;
		if (World->SweepSingleByChannel(CapsuleHit, CapsuleCenter, CapsuleCenter, FQuat::Identity, ECC_Visibility, CapsuleShape, CapsuleParams))
		{
			const FVector PushDirection = CapsuleHit.ImpactNormal.IsNearlyZero() ? FVector::UpVector : CapsuleHit.ImpactNormal.GetSafeNormal();
			const float PushDistance = CapsuleHit.PenetrationDepth > 0.f
				? CapsuleHit.PenetrationDepth
				: Config.CapsuleCollisionRadius * 0.25f;
			OutLocation += PushDirection * PushDistance;
		}
	}

	const float UpDot = FVector::DotProduct(GroundHit.ImpactNormal.GetSafeNormal(), FVector::UpVector);
	return UpDot >= CosMaxSlope;
}

bool UPreviewBlueprintLibrary::TryProjectToNavigation(UWorld* World, const FNeonAbilityPreviewConfig& Config, FVector& Location)
{
	if (!Config.bRequireNavigation || !World)
	{
		return true;
	}

	if (const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
	{
		FNavLocation NavLocation;
		if (!NavSys->ProjectPointToNavigation(Location, NavLocation, FVector(Config.NavQueryExtent)))
		{
			return false;
		}

		Location = NavLocation.Location;
	}

	return true;
}

bool UPreviewBlueprintLibrary::ResolvePreviewStartLocation(AActor* AvatarActor, FName SocketName, const FVector& PreviewOffset, FVector& OutLocation)
{
	if (!AvatarActor)
	{
		return false;
	}

	OutLocation = AvatarActor->GetActorLocation();

	ANeonCharacterBase* Character = Cast<ANeonCharacterBase>(AvatarActor);
	if (!Character)
	{
		return true;
	}

	if (USkinnedMeshComponent* Mesh = Character->GetMesh())
	{
		if (SocketName != NAME_None && (Mesh->DoesSocketExist(SocketName) || Mesh->GetBoneIndex(SocketName) != INDEX_NONE))
		{
			OutLocation = Mesh->GetSocketLocation(SocketName);
		}
	}

	OutLocation += AvatarActor->GetActorTransform().TransformVectorNoScale(PreviewOffset);
	return true;
}
