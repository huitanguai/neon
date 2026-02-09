// Shared preview handler implementations (unified driver).

#include "AbilitySystem/Abilities/Hero/Hero1002/NeonAbilityPreviewTypes.h"

#include "DrawDebugHelpers.h"
#include "AbilitySystem/Abilities/Hero/Hero1002/PreviewEffectComponent.h"
#include "Components/DecalComponent.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/GameplayStaticsTypes.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "TimerManager.h"

static FRotator GetControlRotationForPath(const UPreviewEffectComponent& Component)
	{
		if (const APawn* Pawn = Cast<APawn>(Component.GetOwner()))
	{
			return Pawn->GetControlRotation();
		}
		return Component.GetOwner() ? Component.GetOwner()->GetActorRotation() : FRotator::ZeroRotator;
	}

static bool ComputePathPrediction(UPreviewEffectComponent& Component, const FNeonAbilityPreviewParams& Params, const FNeonAbilityPathPreviewParams& PathParams, FPredictProjectilePathResult& OutResult, FVector& OutStartLocation)
	{
		if (!Component.GetWorld() || !Component.GetOwner())
		{
			return false;
		}

		UPreviewBlueprintLibrary::ResolvePreviewStartLocation(Component.GetOwner(), Params.PreviewStartSocket, Params.PreviewOffset, OutStartLocation);
		
		const FRotator ControlRot = GetControlRotationForPath(Component);

		FPredictProjectilePathParams ProjectilePathParams;
		ProjectilePathParams.StartLocation = OutStartLocation;
		ProjectilePathParams.LaunchVelocity = ControlRot.Vector() * PathParams.LaunchSpeed;
		ProjectilePathParams.bTraceWithCollision = true;
		ProjectilePathParams.ProjectileRadius = PathParams.ProjectileRadius;
		ProjectilePathParams.MaxSimTime = PathParams.MaxSimTime;
		ProjectilePathParams.bTraceWithChannel = true;
		ProjectilePathParams.TraceChannel = ECC_Visibility;
		ProjectilePathParams.ActorsToIgnore.Add(Component.GetOwner());
		ProjectilePathParams.SimFrequency = PathParams.SimFrequency;
		ProjectilePathParams.DrawDebugType = PathParams.bShowDebug ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None;
		ProjectilePathParams.bTraceComplex = false;
		ProjectilePathParams.OverrideGravityZ = Component.GetWorld()->GetGravityZ() * PathParams.GravityScale;

		return UGameplayStatics::PredictProjectilePath(&Component, ProjectilePathParams, OutResult);
	}

static void ApplyBeamParams(UNiagaraComponent* BeamComp, const FNeonPreviewBeamParams& BeamParams, FVector EndLocation)
	{
		if (BeamComp && !BeamParams.BeamEndParameterName.IsNone())
		{
			BeamComp->SetVectorParameter(BeamParams.BeamEndParameterName, EndLocation);
		}
	}

static void ApplyCustomDepth(const FNeonAbilityPreviewParams& Params, UNiagaraComponent* NiagaraComponent)
	{
		if (NiagaraComponent && Params.bNiagaraUseCustomDepth)
		{
			NiagaraComponent->SetRenderCustomDepth(true);
		}
	}

	FVector ResolveTargetLocation(const FPreviewUpdateContext& Context)
	{
		return ResolvePreviewHitLocation(Context.AimHit);
	}

	class FPathPreviewHandle : public IPreviewHandle
	{
	public:
		explicit FPathPreviewHandle(const FNeonAbilityPathPreviewParams& InParams)
			: PathParams(InParams)
		{
		}

		virtual bool SupportsPath() const override
		{
			return true;
		}

		virtual bool ComputePath(UPreviewEffectComponent& Component, const FNeonAbilityPreviewParams& Params) override
		{
			bHasPath = ComputePathPrediction(Component, Params, PathParams, CachedPathResult, StartLocation);
			return bHasPath;
		}

		virtual const FPredictProjectilePathResult* GetPathResult() const override
		{
			return bHasPath ? &CachedPathResult : nullptr;
		}

		virtual FVector GetResolvedAimLocation() const override
		{
			if (!bHasPath)
			{
				return FVector::ZeroVector;
			}

			if (CachedPathResult.HitResult.IsValidBlockingHit())
			{
				return CachedPathResult.HitResult.ImpactPoint;
			}

			if (CachedPathResult.PathData.Num() > 0)
			{
				return CachedPathResult.PathData.Last().Location;
			}

			return StartLocation;
		}

		virtual FVector GetStartLocation() const override
		{
			return StartLocation;
		}

		virtual UNiagaraComponent* OnSpawn(FPreviewUpdateContext& Context) override
		{
			UpdatePathContext(Context);

			if (!PathParams.PathEffect || !Context.Component.GetWorld())
			{
				if (PathPreviewComponent.IsValid())
				{
					PathPreviewComponent->Deactivate();
				}
				return nullptr;
			}

			if (PathParams.bHideWhenInvalid && !Context.bIsLocationValid)
			{
				if (PathPreviewComponent.IsValid())
				{
					PathPreviewComponent->SetVisibility(false);
					PathPreviewComponent->Deactivate();
				}
				if (Context.Component.PathSplineComponent)
				{
					Context.Component.PathSplineComponent->ClearSplinePoints(true);
				}
				return nullptr;
			}

			USplineComponent* Spline = Context.Component.PathSplineComponent;
			if (!Spline)
			{
				if (AActor* Owner = Context.Component.GetOwner())
				{
					Context.Component.PathSplineComponent = NewObject<USplineComponent>(Owner, TEXT("PreviewPathSpline"));
					Spline = Context.Component.PathSplineComponent;
					if (Spline)
					{
						Spline->SetupAttachment(Owner->GetRootComponent());
						Spline->RegisterComponent();
					}
				}
			}

			const FPredictProjectilePathResult* PathResult = Context.PathResult;
			if (!PathResult || !Spline)
			{
				if (PathPreviewComponent.IsValid())
				{
					PathPreviewComponent->Deactivate();
				}
				return nullptr;
			}

			Spline->ClearSplinePoints(false);
			for (const FPredictProjectilePathPointData& PathPoint : PathResult->PathData)
			{
				Spline->AddSplinePoint(PathPoint.Location, ESplineCoordinateSpace::World, false);
			}
			Spline->UpdateSpline();

			if (!PathPreviewComponent.IsValid())
			{
				PathPreviewComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
					PathParams.PathEffect,
					Spline,
					NAME_None,
					FVector::ZeroVector,
					FRotator::ZeroRotator,
					EAttachLocation::KeepRelativeOffset,
					/*bAutoDestroy*/ false,
					/*bAutoActivate*/ true,
					ENCPoolMethod::None,
					/*bPreCullCheck*/ false);
			}
			else if (PathPreviewComponent->GetAsset() != PathParams.PathEffect)
			{
				PathPreviewComponent->SetAsset(PathParams.PathEffect);
				PathPreviewComponent->ReinitializeSystem();
			}
			else
			{
				PathPreviewComponent->SetVisibility(true, true);
				// PathPreviewComponent->Activate(true);
			}

			ApplyCustomDepth(Context.Params, PathPreviewComponent.Get());
			return PathPreviewComponent.Get();
		}

		virtual void OnUpdate(FPreviewUpdateContext& Context) override
		{
			OnSpawn(Context);
		}

		virtual void Cleanup(UPreviewEffectComponent& Component) override
		{
			if (PathPreviewComponent.IsValid())
			{
				PathPreviewComponent->Deactivate();
				PathPreviewComponent->DestroyComponent();
				PathPreviewComponent.Reset();
			}

			if (Component.PathSplineComponent)
			{
				Component.PathSplineComponent->ClearSplinePoints(true);
			}

			bHasPath = false;
		}

	private:
		bool ClampPathByDistance(float MaxDistance)
		{
			if (MaxDistance <= 0.f)
			{
				return CachedPathResult.PathData.Num() > 0;
			}

			TArray<FPredictProjectilePathPointData>& PathData = CachedPathResult.PathData;
			if (PathData.Num() == 0)
			{
				return false;
			}

			const float MaxDistanceSq = FMath::Square(MaxDistance);
			for (int32 Index = 1; Index < PathData.Num(); ++Index)
			{
				const FVector PrevLocation = PathData[Index - 1].Location;
				const FVector CurrLocation = PathData[Index].Location;
				const float CurrDistanceSq = FVector::DistSquared(StartLocation, CurrLocation);
				if (CurrDistanceSq > MaxDistanceSq)
				{
					const FVector Segment = CurrLocation - PrevLocation;
					const float SegmentSizeSq = Segment.SizeSquared();
					if (SegmentSizeSq > KINDA_SMALL_NUMBER)
					{
						const FVector FromStart = PrevLocation - StartLocation;
						const float A = SegmentSizeSq;
						const float B = 2.f * FVector::DotProduct(FromStart, Segment);
						const float C = FromStart.SizeSquared() - MaxDistanceSq;
						const float Discriminant = (B * B) - (4.f * A * C);
						const float SqrtDiscriminant = Discriminant > 0.f ? FMath::Sqrt(Discriminant) : 0.f;
						const float Alpha = (-B + SqrtDiscriminant) / (2.f * A);
						PathData[Index].Location = PrevLocation + Segment * FMath::Clamp(Alpha, 0.f, 1.f);
					}
					else
					{
						PathData[Index].Location = PrevLocation;
					}
					PathData.SetNum(Index + 1, false);
					CachedPathResult.HitResult = FHitResult();
					return true;
				}
			}

			return true;
		}

		void UpdatePathContext(FPreviewUpdateContext& Context)
		{
			if (!ComputePath(Context.Component, Context.Params))
			{
				Context.PathResult = nullptr;
				Context.PathStartLocation = FVector::ZeroVector;
				return;
			}

			if (!ClampPathByDistance(Context.Params.MaxDistance))
			{
				bHasPath = false;
				Context.PathResult = nullptr;
				Context.PathStartLocation = FVector::ZeroVector;
				return;
			}

			Context.PathResult = GetPathResult();
			Context.PathStartLocation = GetStartLocation();

			if (Context.PathResult)
			{
				const FVector ResolvedLocation = GetResolvedAimLocation();
				Context.AimHit.ImpactPoint = ResolvedLocation;
				Context.AimHit.Location = ResolvedLocation;
				Context.AimHit.bBlockingHit = true;
				Context.bIsLocationValid = true;
			}
		}

		FNeonAbilityPathPreviewParams PathParams;
		TWeakObjectPtr<UNiagaraComponent> PathPreviewComponent;
		FPredictProjectilePathResult CachedPathResult;
		FVector StartLocation = FVector::ZeroVector;
		bool bHasPath = false;
	};

	class FBeamPreviewHandle : public IPreviewHandle
	{
	public:
		explicit FBeamPreviewHandle(const FNeonPreviewBeamParams& InParams)
			: BeamParams(InParams)
		{
		}

		virtual UNiagaraComponent* OnSpawn(FPreviewUpdateContext& Context) override
		{
			if (!BeamParams.BeamEffect)
			{
				return nullptr;
			}

			if (BeamParams.bHideWhenInvalid && !Context.bIsLocationValid)
			{
				if (BeamPreviewComponent.IsValid())
				{
					BeamPreviewComponent->SetVisibility(false);
					BeamPreviewComponent->Deactivate();
				}
				return nullptr;
			}

			const bool bShouldShow = Context.AimHit.bBlockingHit || BeamParams.bUseDirectionOnMiss;
			if (!bShouldShow)
			{
				if (BeamPreviewComponent.IsValid())
				{
					BeamPreviewComponent->Deactivate();
				}
				return nullptr;
			}

			FVector StartLocation = Context.AvatarLocation;
			UPreviewBlueprintLibrary::ResolvePreviewStartLocation(Context.Component.GetOwner(), Context.Params.PreviewStartSocket, Context.Params.PreviewOffset, StartLocation);

			if (!BeamPreviewComponent.IsValid())
			{
				BeamPreviewComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
					Context.Component.GetWorld(),
					BeamParams.BeamEffect,
					StartLocation,
					FRotator::ZeroRotator,
					FVector::OneVector,
					/*bAutoDestroy*/ false,
					/*bAutoActivate*/ true,
					ENCPoolMethod::None,
					/*bPreCullCheck*/ false);
			}
			else
			{
				BeamPreviewComponent->SetVisibility(true, true);
				// BeamPreviewComponent->Activate(true);
			}

			if (BeamPreviewComponent.IsValid() && !BeamPreviewComponent->GetAttachParent())
			{
				BeamPreviewComponent->SetWorldLocation(StartLocation);
			}

			const FVector TargetLocation = ResolveTargetLocation(Context);
			ApplyBeamParams(BeamPreviewComponent.Get(), BeamParams, TargetLocation);
			ApplyCustomDepth(Context.Params, BeamPreviewComponent.Get());

			return BeamPreviewComponent.Get();
		}

		virtual void OnUpdate(FPreviewUpdateContext& Context) override
		{
			OnSpawn(Context);
		}

		virtual void Cleanup(UPreviewEffectComponent& Component) override
		{
			if (BeamPreviewComponent.IsValid())
			{
				BeamPreviewComponent->Deactivate();
				BeamPreviewComponent->DestroyComponent();
				BeamPreviewComponent.Reset();
			}
		}

	private:
		FNeonPreviewBeamParams BeamParams;
		TWeakObjectPtr<UNiagaraComponent> BeamPreviewComponent;
	};

	class FEndpointNiagaraPreviewHandle : public IPreviewHandle
	{
	public:
		explicit FEndpointNiagaraPreviewHandle(const FNeonPreviewEndpointNiagaraParams& InParams)
			: Params(InParams)
		{
		}

		virtual UNiagaraComponent* OnSpawn(FPreviewUpdateContext& Context) override
		{
			if (!Params.Effect || !Context.Component.GetWorld())
			{
				return nullptr;
			}

			if (Params.bHideWhenInvalid && !Context.bIsLocationValid)
			{
				if (EndpointPreviewComponent.IsValid())
				{
					EndpointPreviewComponent->SetVisibility(false);
					EndpointPreviewComponent->Deactivate();
				}
				return nullptr;
			}

			const bool bShouldShow = Context.AimHit.bBlockingHit || Params.bUseDirectionOnMiss;
			if (!bShouldShow)
			{
				if (EndpointPreviewComponent.IsValid())
				{
					EndpointPreviewComponent->Deactivate();
				}
				return nullptr;
			}

			const FVector TargetLocation = ResolveTargetLocation(Context);
			const FVector SpawnLocation = TargetLocation + FVector(0.f, 0.f, Params.ZOffset);
			FRotator LookRotation = Params.bFaceOwner
				? (Context.AvatarLocation - TargetLocation).GetSafeNormal().Rotation()
				: FRotator::ZeroRotator;
			LookRotation.Pitch = 0.f;
			LookRotation.Yaw += Params.YawOffset;

			if (!EndpointPreviewComponent.IsValid())
			{
				EndpointPreviewComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
					Context.Component.GetWorld(),
					Params.Effect,
					SpawnLocation,
					LookRotation,
					Params.Scale,
					/*bAutoDestroy*/ false,
					/*bAutoActivate*/ true,
					ENCPoolMethod::None,
					/*bPreCullCheck*/ true);
			}
			else
			{
				EndpointPreviewComponent->SetVisibility(true, true);
				// EndpointPreviewComponent->Activate(true);
				EndpointPreviewComponent->SetWorldLocationAndRotation(SpawnLocation, LookRotation);
				EndpointPreviewComponent->SetWorldScale3D(Params.Scale);
			}

			ApplyCustomDepth(Context.Params, EndpointPreviewComponent.Get());
			return EndpointPreviewComponent.Get();
		}

		virtual void OnUpdate(FPreviewUpdateContext& Context) override
		{
			OnSpawn(Context);
		}

		virtual void Cleanup(UPreviewEffectComponent& Component) override
		{
			if (EndpointPreviewComponent.IsValid())
			{
				EndpointPreviewComponent->Deactivate();
				EndpointPreviewComponent->DestroyComponent();
				EndpointPreviewComponent.Reset();
			}
		}

	private:
		FNeonPreviewEndpointNiagaraParams Params;
		TWeakObjectPtr<UNiagaraComponent> EndpointPreviewComponent;
	};

	class FEndpointDecalPreviewHandle : public IPreviewHandle
	{
	public:
		explicit FEndpointDecalPreviewHandle(const FNeonAbilityPreviewDecalParams& InParams)
			: Params(InParams)
		{
		}

		virtual UNiagaraComponent* OnSpawn(FPreviewUpdateContext& Context) override
		{
			if (!Params.DecalMaterial)
			{
				return nullptr;
			}

			if (Params.bHideWhenInvalid && !Context.bIsLocationValid)
			{
				if (EndpointDecalComponent.IsValid())
				{
					EndpointDecalComponent->SetVisibility(false);
				}
				return nullptr;
			}

			const bool bShouldShow = Context.AimHit.bBlockingHit || Params.bUseDirectionOnMiss;
			if (!bShouldShow)
			{
				if (EndpointDecalComponent.IsValid())
				{
					EndpointDecalComponent->SetVisibility(false);
				}
				return nullptr;
			}

			const FVector TargetLocation = ResolveTargetLocation(Context);
			const FVector SpawnLocation = TargetLocation + FVector(0.f, 0.f, Params.DecalZOffset);
			FRotator DecalRotation = FRotator(90.f, 0.f, 0.f);
			if (Params.bFaceOwner)
			{
				DecalRotation = (Context.AvatarLocation - TargetLocation).GetSafeNormal().Rotation();
				DecalRotation.Pitch = 0.f;
				DecalRotation.Roll = 0.f;
			}
			DecalRotation.Yaw += Params.YawOffset;

			if (!EndpointDecalComponent.IsValid())
			{
				if (UWorld* World = Context.Component.GetWorld())
				{
					EndpointDecalComponent = UGameplayStatics::SpawnDecalAtLocation(
						World,
						Params.DecalMaterial,
						Params.DecalScale,
						SpawnLocation,
						DecalRotation,
						0.f);
				}
			}
			else
			{
				EndpointDecalComponent->SetVisibility(true);
				EndpointDecalComponent->SetWorldLocationAndRotation(SpawnLocation, DecalRotation);
				EndpointDecalComponent->SetWorldScale3D(Params.DecalScale);
			}

			return nullptr;
		}

		virtual void OnUpdate(FPreviewUpdateContext& Context) override
		{
			OnSpawn(Context);
		}

		virtual void Cleanup(UPreviewEffectComponent& Component) override
		{
			if (EndpointDecalComponent.IsValid())
			{
				EndpointDecalComponent->DestroyComponent();
				EndpointDecalComponent.Reset();
			}
		}

	private:
		FNeonAbilityPreviewDecalParams Params;
		TWeakObjectPtr<UDecalComponent> EndpointDecalComponent;
	};

	class FFinishEffectPreviewHandle : public IPreviewHandle
	{
	public:
		FFinishEffectPreviewHandle(TObjectPtr<UNiagaraSystem> InEffect, float InDuration)
			: Effect(InEffect)
			, Duration(InDuration)
		{
		}

		virtual UNiagaraComponent* OnSpawn(FPreviewUpdateContext& Context) override
		{
			return nullptr;
		}

		virtual void OnCleanup(UPreviewEffectComponent& Component, const FVector& LastAimLocation) override
		{
			if (!Effect || !Component.GetWorld() || !Component.bHasLastAimLocation)
			{
				return;
			}
			const FVector SpawnLocation = LastAimLocation;
			const bool bAutoDestroy = Duration <= 0.f;
			UNiagaraComponent* FinishComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				Component.GetWorld(),
				Effect,
				SpawnLocation,
				FRotator::ZeroRotator,
				FVector::OneVector,
				bAutoDestroy,
				true,
				ENCPoolMethod::None,
				false);

			if (FinishComp)
			{
				ApplyCustomDepth(Component.CurrentParams, FinishComp);
				Component.FinishEffectComponent = FinishComp;
				if (Duration > 0.f)
				{
					FinishComp->SetAutoDestroy(false);
					if (UWorld* World = Component.GetWorld())
					{
						World->GetTimerManager().SetTimer(Component.FinishEffectTimerHandle, &Component, &UPreviewEffectComponent::CleanupFinishEffect, Duration, false);
					}
				}
				else
				{
					FinishComp->SetAutoDestroy(true);
				}
			}
		}

	private:
		TObjectPtr<UNiagaraSystem> Effect = nullptr;
		float Duration = 0.f;
	};

	TSharedPtr<IPreviewHandle> MakeHandleFromEntry(const FPreviewHandleEntry& Entry)
	{
		switch (Entry.Type)
		{
		case EPreviewHandleType::Path:
			return MakeShared<FPathPreviewHandle>(Entry.PathParams);
		case EPreviewHandleType::Beam:
			return MakeShared<FBeamPreviewHandle>(Entry.BeamParams);
		case EPreviewHandleType::EndpointNiagara:
			return MakeShared<FEndpointNiagaraPreviewHandle>(Entry.EndpointNiagaraParams);
		case EPreviewHandleType::EndpointDecal:
			return MakeShared<FEndpointDecalPreviewHandle>(Entry.EndpointDecalParams);
		case EPreviewHandleType::FinishEffect:
			return MakeShared<FFinishEffectPreviewHandle>(Entry.FinishEffect, Entry.FinishEffectDuration);
		}
		return nullptr;
	}
void BuildPreviewHandleList(const FNeonAbilityPreviewParams& Params, TArray<TSharedPtr<IPreviewHandle>>& OutHandles)
{
	TArray<TSharedPtr<IPreviewHandle>> PathHandles;
	TArray<TSharedPtr<IPreviewHandle>> OtherHandles;

	for (const FPreviewHandleEntry& Entry : Params.PreviewHandles)
	{
		if (TSharedPtr<IPreviewHandle> Handle = MakeHandleFromEntry(Entry))
		{
			if (Entry.Type == EPreviewHandleType::Path)
			{
				PathHandles.Add(Handle);
			}
			else
			{
				OtherHandles.Add(Handle);
			}
		}
	}

	const EPreviewVisualFlags Flags = static_cast<EPreviewVisualFlags>(Params.VisualFlags);
	if (PathHandles.Num() + OtherHandles.Num() > 0)
	{
		OutHandles.Append(PathHandles);
		OutHandles.Append(OtherHandles);
		return;
	}

	if (EnumHasAnyFlags(Flags, EPreviewVisualFlags::Path))
	{
		PathHandles.Add(MakeShared<FPathPreviewHandle>(Params.PathPreview));
	}
	if (EnumHasAnyFlags(Flags, EPreviewVisualFlags::Beam) && Params.BeamParams.BeamEffect)
	{
		OtherHandles.Add(MakeShared<FBeamPreviewHandle>(Params.BeamParams));
	}
	if (EnumHasAnyFlags(Flags, EPreviewVisualFlags::EndpointNiagara) && Params.EndpointNiagara.Effect)
	{
		OtherHandles.Add(MakeShared<FEndpointNiagaraPreviewHandle>(Params.EndpointNiagara));
	}
	if (EnumHasAnyFlags(Flags, EPreviewVisualFlags::EndpointDecal) && Params.EndpointDecal.DecalMaterial)
	{
		OtherHandles.Add(MakeShared<FEndpointDecalPreviewHandle>(Params.EndpointDecal));
	}
	if (Params.FinishEffect)
	{
		OtherHandles.Add(MakeShared<FFinishEffectPreviewHandle>(Params.FinishEffect, Params.FinishEffectDuration));
	}

	OutHandles.Append(PathHandles);
	OutHandles.Append(OtherHandles);
}
