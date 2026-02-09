// Copyright NeonGame

#pragma once

#include "CoreMinimal.h"
#include "NeonAbilityPreviewTypes.h"
#include "Components/ActorComponent.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PreviewEffectComponent.generated.h"

class USplineComponent;
struct FPredictProjectilePathResult;

/**
 * Component that manages spawning/updating/cleaning a local preview effect (Niagara + optional sound).
 */
UCLASS(ClassGroup = (Custom), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class NEONGAME_API UPreviewEffectComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPreviewEffectComponent();

	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Set the preview parameters used for spawning/updating the preview. Update the handles
	UFUNCTION(BlueprintCallable, Category = "ConditionalRelease|Preview")
	void SetPreviewParams(const FNeonAbilityPreviewParams& Params);

	// Spawn (or respawn) the preview effect at the desired aim location, facing the avatar. Must be called before StartPreview Tick
	// Since SpawnPreviewAt will stop the preview tick
	UFUNCTION(BlueprintCallable, Category = "ConditionalRelease|Preview")
	void SpawnPreviewAt(FHitResult AimHitResult = FHitResult());

	// Convenience helper to configure, spawn, and start ticking a preview if one isn't already active.
	UFUNCTION(BlueprintCallable, Category = "ConditionalRelease|Preview")
	bool StartPreview(const FNeonAbilityPreviewParams& Params);

	// Start a preview using a preset data asset.
	UFUNCTION(BlueprintCallable, Category = "ConditionalRelease|Preview")
	bool StartPreviewFromPreset(const UPreviewEffectPreset* Preset);

	// Update the preview transform to follow a new aim location.
	UFUNCTION(BlueprintCallable, Category = "ConditionalRelease|Preview")
	void UpdatePreviewTransform(FHitResult AimHitResult = FHitResult());
	
	UFUNCTION(BlueprintCallable, Category = "ConditionalRelease|Preview")
	void StopPreviewTick();

	// Stop sound and destroy the preview component if it exists.
	UFUNCTION(BlueprintCallable, Category = "ConditionalRelease|Preview")
	void CleanupPreview();

	UFUNCTION(BlueprintPure, Category = "ConditionalRelease|Preview")
	int32 GetPreviewSoundId() const { return PreviewSoundPlayingId; }

	UFUNCTION(BlueprintPure, Category = "ConditionalRelease|Preview")
	bool IsPreviewActive() const { return bIsInUse; }

	UFUNCTION(BlueprintPure, Category = "ConditionalRelease|Preview")
	bool GetLastValidAimLocation(FVector& OutAimLocation) const;

	// Find or add the preview component to the owning actor.
	UFUNCTION(BlueprintCallable, Category = "ConditionalRelease|Preview", meta = (DefaultToSelf = "OwnerActor"))
	static UPreviewEffectComponent* GetOrCreatePreviewEffectComponent(AActor* OwnerActor, bool bReplicatePreview = false);
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	friend class FPathPreviewHandle;
	friend class FBeamPreviewHandle;
	friend class FEndpointNiagaraPreviewHandle;
	friend class FEndpointDecalPreviewHandle;
	friend class FFinishEffectPreviewHandle;
	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "ConditionalRelease|Preview", meta = (AllowPrivateAccess = "true"))
	FNeonAbilityPreviewParams CurrentParams;

	UPROPERTY()
	TObjectPtr<USplineComponent> PathSplineComponent = nullptr;

	int32 PreviewSoundPlayingId = INDEX_NONE;

	FVector LastAimLocation = FVector::ZeroVector;
	bool bHasLastAimLocation = false;
	bool bIsPreviewLocationValid = false;

	bool bIsInUse = false;

	bool bReplicatedPreviewActive = false;
	bool bSpawnedLocally = false;

	FTimerHandle FinishEffectTimerHandle;
	TWeakObjectPtr<UNiagaraComponent> FinishEffectComponent;

	TArray<TSharedPtr<IPreviewHandle>> ActiveHandles;

	UFUNCTION(Server, Reliable)
	void ServerStartPreview(const FNeonAbilityPreviewParams& Params, FHitResult AimHit);

	UFUNCTION(Server, Reliable)
	void ServerStopPreview();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastSpawnPreview(const FNeonAbilityPreviewParams& Params, FHitResult AimHit);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastCleanupPreview();

	void CleanupPreviewLocal();
	void CleanupFinishEffect();

	void BuildHandles();
	void ClearHandles();
	void DispatchSpawn(const FHitResult& AimHitResult);
	void DispatchUpdate(FHitResult AimHitResult);
};

UCLASS()
class NEONGAME_API UPreviewBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "ConditionalRelease|Preview")
	static UPreviewEffectComponent* StartConditionalPreview(AActor* AvatarActor, const FNeonAbilityPreviewParams& Params);

	UFUNCTION(BlueprintCallable, Category = "ConditionalRelease|Preview")
	static UPreviewEffectComponent* StartConditionalPreviewWithPreset(AActor* AvatarActor, const UPreviewEffectPreset* Preset);

	UFUNCTION(BlueprintCallable, Category = "ConditionalRelease|Preview")
	static bool ResolvePreviewAimHitResult(AActor* AvatarActor, const FNeonAbilityPreviewParams& Params, FHitResult& OutHit);

	static bool ResolvePreviewStartLocation(AActor* AvatarActor, FName SocketName, const FVector& PreviewOffset, FVector& OutLocation);
	
	UFUNCTION(BlueprintCallable, Category = "ConditionalRelease|Preview")
	static bool BuildPreviewParamsFromPreset(const UPreviewEffectPreset* Preset, FNeonAbilityPreviewParams& OutParams);

private:
	static bool ResolvePreset(const UPreviewEffectPreset* Preset, FNeonAbilityPreviewParams& OutParams);
	static bool IsWithinMaxDistance(const AActor* AvatarActor, const FVector& Location, float MaxDistance);
	static bool HasCeilingClearance(UWorld* World, const AActor* AvatarActor, const FVector& Location, float Clearance);
	static bool TryFindStandableLocation(UWorld* World, const AActor* AvatarActor, const FHitResult& AimHit, const FNeonAbilityPreviewConfig& Config, FVector& OutLocation);
	static bool TryProjectToNavigation(UWorld* World, const FNeonAbilityPreviewConfig& Config, FVector& Location);
};
