#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Components/DecalComponent.h"
#include "Templates/SharedPointer.h"
#include "Kismet/GameplayStaticsTypes.h"
#include "NeonAbilityPreviewTypes.generated.h"

class UAkAudioEvent;
class UNiagaraSystem;
class UMaterialInterface;
class UNiagaraComponent;
class UPreviewEffectComponent;
class UPreviewEffectPreset;
struct FPredictProjectilePathResult;

USTRUCT(BlueprintType)
struct FNeonAbilityPreviewDecalParams
{
	GENERATED_BODY()

	// If true, face the decal toward the owner; otherwise keep decal rotation fixed.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bFaceOwner = false;

	// Extra yaw offset applied after facing.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview", meta = (EditCondition = "bFaceOwner"))
	float YawOffset = 0.f;

	// Decal material to display; leave null to disable.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	TObjectPtr<UMaterialInterface> DecalMaterial = nullptr;

	// Decal scale.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	FVector DecalScale = FVector(1.f, 1.f, 1.f);

	/*// Decal tint (applied via dynamic material parameter "Color" if present).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	FLinearColor DecalColor = FLinearColor::White;*/

	// Degrees added per update around the impact normal.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float DecalRotationRate = 0.f;

	// Offset applied along world Z for decal placement.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float DecalZOffset = 0.f;

	// If true, place decal at the predicted impact point; otherwise use the aim location.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bDecalAtHitLocation = true;

	// If true, allow updates when using directional fallback.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bUseDirectionOnMiss = false;

	// If true, hide the endpoint decal when the aim location is invalid.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bHideWhenInvalid = true;
};

USTRUCT(BlueprintType)
struct FNeonAbilityPreviewConfig
{
	GENERATED_BODY()

	// Minimum clear height above the preview point (0 to ignore). Fails placement if blocked within this height.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float PreviewCeilingClearance = 0.f;

	// Maximum allowed ground slope (degrees) for standable placement.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float MaxSlopeDegrees = 0.f;

	// If true, require a navigation projection.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bRequireNavigation = false;

	// If true, allow aim traces to fall back to ground when direct aim misses.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bAllowGroundFallback = false;

	// If true, require a standable surface (slope check).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bRequireStandableSurface = false;

	// Vertical trace distance for ground/slope checks.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float GroundTraceDistance = 0.f;

	// Maximum allowed distance between the aim impact point and the downward ground projection (0 to disable).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float MaxGroundProjectionDistance = 0.f;

	// Optional capsule collision check around the preview point (values of zero disable).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float CapsuleCollisionRadius = 0.f;

	// Optional capsule collision check around the preview point (values of zero disable).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float CapsuleCollisionHalfHeight = 0.f;

	// Navigation query extent (uniform) for projection.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float NavQueryExtent = 0.f;
};

USTRUCT(BlueprintType)
struct FNeonAbilityPathPreviewParams
{
	GENERATED_BODY()
	
	// Niagara system used to visualize the predicted path (required for path preview).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	TObjectPtr<UNiagaraSystem> PathEffect = nullptr;

	// If true, fall back to aim direction when the trace misses.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bUseDirectionOnMiss = false;

	// If true, hide the path preview when the aim location is invalid.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bHideWhenInvalid = true;

	// Initial launch speed applied along the control rotation (cm/s).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float LaunchSpeed = 1200.f;

	// Projectile gravity scale applied to world gravity.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float GravityScale = 1.f;

	// Collision radius used for prediction traces (cm).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float ProjectileRadius = 10.f;

	// Prediction duration (seconds).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float MaxSimTime = 4.f;

	// Simulation frequency (steps per second).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float SimFrequency = 20.f;

	// If true, draws debug lines for the predicted path.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bShowDebug = false;

	// Optional decal shown at the path impact/aim point.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	FNeonAbilityPreviewDecalParams DecalParams;
};

UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EPreviewVisualFlags : uint8
{
	None = 0,
	Path = 1 << 0,
	EndpointNiagara = 1 << 1,
	EndpointDecal = 1 << 2,
	Beam = 1 << 3
};

ENUM_CLASS_FLAGS(EPreviewVisualFlags);

USTRUCT(BlueprintType)
struct FNeonPreviewBeamParams
{
	GENERATED_BODY()

	// Beam Niagara to render the link.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	TObjectPtr<UNiagaraSystem> BeamEffect = nullptr;

	// If true, fall back to aim direction when the trace misses.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bUseDirectionOnMiss = false;

	// If true, hide the beam preview when the aim location is invalid.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bHideWhenInvalid = true;

	// Vector parameter driven by beam length (X = distance).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	FName BeamEndParameterName = NAME_None;
};

USTRUCT(BlueprintType)
struct FNeonPreviewEndpointNiagaraParams
{
	GENERATED_BODY()

	// Whether the endpoint Niagara faces back toward the owner.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bFaceOwner = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	TObjectPtr<UNiagaraSystem> Effect = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	FVector Scale = FVector::OneVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	float ZOffset = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview", meta = (EditCondition = "bFaceOwner"))
	float YawOffset = 0.f;

	// If true, allow updates when using directional fallback.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bUseDirectionOnMiss = false;

	// If true, hide the endpoint Niagara when the aim location is invalid.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bHideWhenInvalid = true;
};

	UENUM(BlueprintType)
	enum class EPreviewHandleType : uint8
	{
		Path,
		Beam,
		EndpointNiagara,
		EndpointDecal,
		FinishEffect
	};

	USTRUCT(BlueprintType)
	struct FPreviewHandleEntry
	{
		GENERATED_BODY()

		UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|Handle")
		EPreviewHandleType Type = EPreviewHandleType::Path;

		UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|Handle")
		FNeonAbilityPathPreviewParams PathParams;

		UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|Handle")
		FNeonPreviewBeamParams BeamParams;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|Handle")
	FNeonPreviewEndpointNiagaraParams EndpointNiagaraParams;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|Handle")
	FNeonAbilityPreviewDecalParams EndpointDecalParams;

		UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|Handle")
		TObjectPtr<UNiagaraSystem> FinishEffect = nullptr;

		UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|Handle", meta = (ClampMin = "0.0"))
		float FinishEffectDuration = 0.f;
	};

USTRUCT(BlueprintType)
struct FNeonAbilityPreviewParams
{
	GENERATED_BODY()

	// Visual selection flags (choose explicitly; use BuildVisualFlags as an optional helper).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview", meta = (Bitmask, BitmaskEnum = "/Script/NeonGame.EPreviewVisualFlags"))
	int32 VisualFlags = 0;

	// Maximum allowed distance from the avatar to the preview point (cm).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview", meta = (ClampMin = "0.0"))
	float MaxDistance = 5000.f;

	// Path preview parameters (shown when Path flag is set).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview", meta = (EditCondition = "VisualFlags & \"/Script/NeonGame.EPreviewVisualFlags::Path"))
	FNeonAbilityPathPreviewParams PathPreview;

	// Endpoint Niagara parameters (shown when EndpointNiagara flag is set).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview", meta = (EditCondition = "VisualFlags & \"/Script/NeonGame.EPreviewVisualFlags::EndpointNiagara"))
	FNeonPreviewEndpointNiagaraParams EndpointNiagara;

	// Endpoint decal parameters (shown when EndpointDecal flag is set).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview", meta = (EditCondition = "VisualFlags & \"/Script/NeonGame.EPreviewVisualFlags::EndpointDecal"))
	FNeonAbilityPreviewDecalParams EndpointDecal;

	// Beam rendering parameters (shown when Beam flag is set).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview", meta = (EditCondition = "VisualFlags & \"/Script/NeonGame.EPreviewVisualFlags::Beam"))
	FNeonPreviewBeamParams BeamParams;
	
	// Optional socket used for path start (fallback: avatar location).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Preview")
	FName PreviewStartSocket = NAME_None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	FVector PreviewOffset = FVector::ZeroVector;

	// Optional sound to play while the preview is active.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|Sound")
	TObjectPtr<UAkAudioEvent> PreviewSound = nullptr;

	// If > 0, force-destroys the finish effect after this duration (seconds). If 0, lets Niagara auto-handle.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|FinishEffect", meta = (ClampMin = "0.0"))
	float FinishEffectDuration = 0.f;

	// Optional effect to play when the preview is cleaned up (at the last aim location).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|FinishEffect", meta = (EditCondition = "FinishEffectDuration > 0.f"))
	TObjectPtr<UNiagaraSystem> FinishEffect = nullptr;

	// If true, replicate preview start/stop.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bReplicatePreview = false;

	// Optional placement validation for indicator/beam previews.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|Placement")
	bool bValidatePreviewLocation = false;

	// Placement rules applied when bValidatePreviewLocation is true (indicator/beam).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|Placement", meta = (EditCondition = "bValidatePreviewLocation"))
	FNeonAbilityPreviewConfig PreviewPlacementConfig;

	// Preview handles (presence implies use).
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview|Handles")
	TArray<FPreviewHandleEntry> PreviewHandles;

	// Path preview parameters (used when a path effect is provided). TODO YK
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Preview")
	bool bNiagaraUseCustomDepth = false;
};

struct FPreviewUpdateContext
{
	UPreviewEffectComponent& Component;
	const FNeonAbilityPreviewParams& Params;
	FVector AvatarLocation = FVector::ZeroVector;
	FHitResult AimHit;
	bool bIsLocationValid = false;
	const FPredictProjectilePathResult* PathResult = nullptr;
	FVector PathStartLocation = FVector::ZeroVector;
};

inline FVector ResolvePreviewHitLocation(const FHitResult& Hit)
{
	if (Hit.IsValidBlockingHit())
	{
		return Hit.ImpactPoint;
	}
	if (!Hit.Location.IsNearlyZero())
	{
		return Hit.Location;
	}
	if (!Hit.TraceEnd.IsNearlyZero())
	{
		return Hit.TraceEnd;
	}
	return FVector::ZeroVector;
}

class IPreviewHandle
{
public:
	virtual ~IPreviewHandle() = default;
	virtual UNiagaraComponent* OnSpawn(FPreviewUpdateContext& Context) = 0;
	virtual void OnUpdate(FPreviewUpdateContext& Context) { OnSpawn(Context); }
	virtual void OnCleanup(UPreviewEffectComponent& Component, const FVector& LastAimLocation) { Cleanup(Component); }
	virtual void Cleanup(UPreviewEffectComponent& Component) {}
	// Optional path support (only implemented by path handles).
	virtual bool SupportsPath() const { return false; }
	virtual bool ComputePath(UPreviewEffectComponent& Component, const FNeonAbilityPreviewParams& Params) { return false; }
	virtual const FPredictProjectilePathResult* GetPathResult() const { return nullptr; }
	virtual FVector GetResolvedAimLocation() const { return FVector::ZeroVector; }
	virtual FVector GetStartLocation() const { return FVector::ZeroVector; }
};

class FPathPreviewHandle;
class FBeamPreviewHandle;
class FEndpointNiagaraPreviewHandle;
class FEndpointDecalPreviewHandle;
class FFinishEffectPreviewHandle;

UCLASS(BlueprintType)
class NEONGAME_API UPreviewEffectPreset : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Preview")
	FNeonAbilityPreviewParams PreviewParams;
};

// Handle builders and helpers
void BuildPreviewHandleList(const FNeonAbilityPreviewParams& Params, TArray<TSharedPtr<IPreviewHandle>>& OutHandles);
