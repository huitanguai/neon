// Melee Trace Component v1.0 实现初步的精细化碰撞检测，后续有性能问题需进一步优化

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NeonMeleeTraceCommon.h"
#include "Engine/EngineBaseTypes.h"
#include "Delegates/DelegateCombinations.h"
#include "NeonMeleeTraceComponent.generated.h"

class ANeonAICharacter;
struct FGameplayTag;
struct FHitResult;
struct FCollisionQueryParams;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNeonMeleeTraceStart, FNeonMeleeTraceInstanceHandle, TraceHandle, bool, bUseCustomHitDir, float, CustomHitDir);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNeonMeleeTraceEnd, int32, HitCount, FNeonMeleeTraceInstanceHandle, TraceHandle);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNeonMeleeTraceHit, const FHitResult&, HitResult, const FGameplayTag&, GameplayTag, FNeonMeleeTraceInstanceHandle, TraceHandle);


UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonMeleeTraceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeonMeleeTraceComponent();
	virtual void TickComponent(float DeltaTime,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	virtual void BeginPlay() override;

	virtual void OnRegister() override;
	virtual void OnUnregister() override;

	// Starts trace and uses Context object to generate and later retrieve unique handle for the trace that has been
	// started. Using this has a known limitation of only one trace being active per Context object. This is fine
	// in most cases as for example each anim notify state is a unique object and it can only control one trace.
	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	void StartTraceWithContext(const FNeonMeleeTraceInfo& MeleeTraceInfo, const UObject* Context);

	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	void EndTraceWithContext(const UObject* Context);

	// Starts trace and returns a unique handle for this given trace. To stop it, EndTrace must be called with
	// the same handle structure. Owner is responsible for storing the handle.
	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	FNeonMeleeTraceInstanceHandle StartTrace(const FNeonMeleeTraceInfo& MeleeTraceInfo);

	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	void EndTrace(FNeonMeleeTraceInstanceHandle MeleeTraceInstanceHandle);

	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	void ForceEndAllTraces();

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	bool IsAnyTraceActive() const;

	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	void SetTraceChannel(ECollisionChannel NewTraceChannel);

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	ECollisionChannel GetTraceChannel() const;

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	TArray<AActor*> GetActorsHitByTraceWithContext(const UObject* Context) const;

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	TArray<AActor*> GetActorsHitByTrace(const FNeonMeleeTraceInstanceHandle& Handle) const;

	UFUNCTION(BlueprintCallable, Category = "Melee Trace")
	static void InvalidateMeleeTraceHandle(UPARAM(Ref) FNeonMeleeTraceInstanceHandle& Handle);

	UFUNCTION(BlueprintPure, Category = "Melee Trace")
	static bool IsMeleeTraceHandleValid(const FNeonMeleeTraceInstanceHandle& Handle);

	static void GetTraceSamples(const UMeshComponent* MeshComponent,
		int32 TraceDensity,
		const FName& StartSocketName,
		const FName& EndSocketName,
		TArray<FVector>& OutSamples);

	const TArray<FNeonActiveMeleeTraceInfo>& GetActiveMeleeTraces() const { return ActiveMeleeTraces; }

	UPROPERTY(BlueprintAssignable, Category = "Melee Trace")
	FNeonMeleeTraceStart OnMeleeTraceStart;

	UPROPERTY(BlueprintAssignable, Category = "Melee Trace")
	FNeonMeleeTraceEnd OnMeleeTraceEnd;

	UPROPERTY(BlueprintAssignable, Category = "Melee Trace")
	FNeonMeleeTraceHit OnMeleeTraceHit;
protected:
	void MeleeTraceUpdate(FNeonActiveMeleeTraceInfo& ActiveMeleeTrace);

	// 物理胶囊体射线检测更新
	void MeleeTraceUpdateByPhysicsBody(FNeonActiveMeleeTraceInfo& ActiveMeleeTrace);
	
public:
	// 物理胶囊体射线检测带旋转
	static bool SweepCapsuleWithRotationByPhysicsBody(
		TArray<FHitResult>& OutHits,
		UWorld* World,
		TEnumAsByte<ECollisionChannel> TraceChannel,
		const FNeonPhysicsBodyState& StartState,
		const FNeonPhysicsBodyState& EndState,
		const FCollisionQueryParams& Params,
		int32 NumSteps,
		bool bDebug = false,
		float DebugDuration = 5.f);
protected:
	
	void InternalStartTrace(const FNeonMeleeTraceInfo& MeleeTraceInfo, uint32 TraceHash);
	void InternalEndTrace(uint32 TraceHash);
	TArray<AActor*> InternalGetActorsHitByTrace(uint32 TraceHash) const;
	uint32 GetContextHash(const UObject* Context) const;
	
	TArray<FNeonActiveMeleeTraceInfo> ActiveMeleeTraces;

	UPROPERTY(EditDefaultsOnly, Category = "Melee Trace")
	TEnumAsByte<ECollisionChannel> TraceChannel;

	static uint32 INVALID_HASH;
	uint32 CalculateNewTraceHash();
	uint32 CalculateNewTraceHashWithContext(const uint32 ContextID);
	void ReleaseTraceHash(const uint32 ContextID);
	uint32 GetTraceHash(const uint32 ContextID) const;
	uint32 CombineHashes(const uint32 LhsHash, const uint32 RhsHash);
	TMap<uint32, uint32> ActiveHashes;

	// Whether to use trace complex option during trace check or not
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Melee Trace")
	bool bTraceComplex = true;

	// Classes that will be as target while checking collisionetc.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Melee Trace")
	TArray<TSubclassOf<AActor>> WatchedClasses;

	// Classes that will be ignored while checking collision, may be friendly AI etc.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Melee Trace")
	TArray<TSubclassOf<AActor>> IgnoredClasses;

	// Profile names that components will be ignored with.
	// May be useful to ignore collision capsule which profile name is 'Pawn' 
	// and collide only with its Character Mesh which profile name is 'CharacterMesh'
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Melee Trace")
	TArray<FName> IgnoredCollisionProfileNames;

	// Checks whether given class should be ignored or not
	bool IsIgnoredClass(const TSubclassOf<AActor>& ActorClass);

	// Checks whether given profile name is ignored or not
	bool IsIgnoredProfileName(const FName& ProfileName);

	// Checks whether target 
	bool IsWatchedClass(const TSubclassOf<AActor>& ActorClass);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Melee Trace")
	TArray<TEnumAsByte<ENetRole>> SupportedNetworkRoles;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Melee Trace")
	TArray<TObjectPtr<UActorComponent>> MeshComponents;

	UPROPERTY(Transient)
	TObjectPtr<ANeonAICharacter> OwnerCharacter;
};
