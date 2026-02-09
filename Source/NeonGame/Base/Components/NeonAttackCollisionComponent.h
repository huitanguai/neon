// Attack Collision Component for melee attack [liuxinghun]
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "NeonAttackCollisionComponent.generated.h"

UENUM(BlueprintType)
enum class ESocketCollisionType : uint8
{
    CT_Line,
	CT_Sphere,
	CT_Capsule,
	CT_Box
};

USTRUCT(BlueprintType)
struct FNeonSocketCollisionData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "FNeonSocketCollisionData")
	FName SocketName;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "FNeonSocketCollisionData")
	ESocketCollisionType SocketCollisionType = ESocketCollisionType::CT_Line;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "SocketCollisionData", meta = (EditCondition = "SocketCollisionType == ESocketCollisionType::CT_Sphere"))
	float SphereRadius = 30.0f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "SocketCollisionData", meta = (EditCondition = "SocketCollisionType == ESocketCollisionType::CT_Capsule"))
	float CapsuleRadius = 20.0f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "SocketCollisionData", meta = (EditCondition = "SocketCollisionType == ESocketCollisionType::CT_Capsule"))
	float CapsuleHalfHeight = 30.0f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "SocketCollisionData", meta = (EditCondition = "SocketCollisionType == ESocketCollisionType::CT_Capsule"))
	FRotator CapsuleRotator = FRotator(0.0f, 0.0f, 0.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "SocketCollisionData", meta = (EditCondition = "SocketCollisionType == ESocketCollisionType::CT_Box"))
	FVector BoxHalfSize = FVector(10.0f, 10.0f, 10.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "SocketCollisionData", meta = (EditCondition = "SocketCollisionType == ESocketCollisionType::CT_Box"))
	FRotator BoxOrientation = FRotator(0.0f, 0.0f, 0.0f);

	UPROPERTY(BlueprintReadOnly, Category = "FNeonSocketCollisionData")
	bool IsSocketValid = false;

	UPROPERTY(BlueprintReadOnly, Category = "FNeonSocketCollisionData")
	TObjectPtr<UPrimitiveComponent> OwnerMeshComponent = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "FNeonSocketCollisionData")
	FGameplayTag AttackGameplayTag;
};

//  Stores informations about component which will cause collision such as:
//  Component - primitive component e.g Static Mesh / Skeletal Mesh etc.
//  Sockets - name of sockets attached to given Component, used to retrieve its location
//  HitActors (not exposed to Blueprints) - actors that were hit during single collision activation
USTRUCT(BlueprintType)
struct FNeonAttackCollisionData
{
	GENERATED_BODY()

	// Default constructor 
// 	FNeonAttackCollisionData()
// 		: MeshComponent( nullptr )
// 		{};
// 
// 	FNeonAttackCollisionData(UPrimitiveComponent* Component, const TArray<FNeonSocketCollisionData>& SocketCollisions)
// 	{
// 		MeshComponent = Component;
// 		SocketCollisions = SocketCollisions;
// 	}

	// Component which will be used to find socket locations from e.g Sword Static Mesh 
	//UPROPERTY(BlueprintReadOnly, Category = "AttackCollisionData")
	//TObjectPtr<UPrimitiveComponent> MeshComponent;

	// Socket Collision Type
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "AttackCollisionData")
	TArray<FNeonSocketCollisionData> SocketCollisions;
};

// Delegate called when there was a collision
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHit, const FHitResult&, HitResult, UPrimitiveComponent*, CollidingComponent, const FGameplayTag&, GameplayTag);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnHitNative, FHitResult, UPrimitiveComponent*, const FGameplayTag&);


// Component which allows to setup in a simple way accurate collision checks.
// It works on the principle of checking whether there is any actor between the socket position in this and the previous frame.
// May be used on Sword Static Mesh, Hand of Character Mesh, Arrow Projectile etc.
UCLASS( ClassGroup=(AttackComponents), meta=(BlueprintSpawnableComponent) )
class NEONGAME_API UNeonAttackCollisionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeonAttackCollisionComponent();

protected:
	virtual void BeginPlay() override;

	// Checks whether given class should be ignored or not
	bool IsIgnoredClass(const TSubclassOf<AActor>& ActorClass);

	// Checks whether given profile name is ignored or not
	bool IsIgnoredProfileName(const FName& ProfileName);

	// Checks whether target 
	bool IsWatchedClass(const TSubclassOf<AActor>& ActorClass);
public:
	// clear cache data
	UFUNCTION(BlueprintCallable, Category = "AttackCollision")
	void Clear();

	// Activates collision
	UFUNCTION(BlueprintCallable, Category = "AttackCollision")
	void ActivateCollision(const TArray<FName>& InSocketNames, const FGameplayTag& AttackGameplayTag);

	// Deactivates collision
	UFUNCTION(BlueprintCallable, Category = "AttackCollision")
	void DeactivateCollision();

	/* Returns true if collision is activated, false otherwise */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "AttackCollision")
	bool IsCollisionActivated() const { return bIsCollisionActivated; }

	UFUNCTION(BlueprintCallable, Category = "AttackCollision")
	void UpdateCollidingComponent(UPrimitiveComponent* Component, const FNeonAttackCollisionData& AttackCollisionData);

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Attack|CollisionData")
	TMap<TObjectPtr<UPrimitiveComponent>, FNeonAttackCollisionData> AttackCollisionsMap;
	//TArray<FNeonAttackCollisionData> AttackCollisions;

	// Hidden property that stores hit actors by this Component 
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Attack|CollisionData")
	TArray<TObjectPtr<AActor>> HitActors;

	// Whether to use trace complex option during trace check or not
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Trace")
	bool bTraceComplex = true;

	// How often there is trace check while collision is activated 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|CollisionCheck")
	float TraceCheckInterval = 0.1f;

	// Classes that will be as target while checking collisionetc.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|CollisionCheck")
	TArray<TSubclassOf<AActor>> WatchedClasses;

	// Classes that will be ignored while checking collision, may be friendly AI etc.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|CollisionCheck")
	TArray<TSubclassOf<AActor>> IgnoredClasses;

	// Profile names that components will be ignored with.
	// May be useful to ignore collision capsule which profile name is 'Pawn' 
	// and collide only with its Character Mesh which profile name is 'CharacterMesh'
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Trace")
	TArray<FName> IgnoredCollisionProfileNames;

	// Types of objects to collide with - Pawn, WordStatic etc.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack|Trace")
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypesToCollideWith;

	// Array storing colliding components
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Attack|CollisionData")
	TArray<FNeonSocketCollisionData> ActiveSocketCollisions;

	// Determines whether collision is activated
	bool bIsCollisionActivated = false;

	// Handle for trace check loop timer
	UPROPERTY()
	FTimerHandle TimerHandle_TraceCheck;

	 // Map storing location of sockets in last frame.
	UPROPERTY()
	TMap<FName, FVector> LastFrameSocketLocations;

protected:	
	void DataCheck();

	// Function called on timer to perform trace check 
	UFUNCTION()
	void TraceCheckLoop();

	 // Does a sphere trace between socket locations in last and current frame,
	 // and check whether there is any colliding object between these locations
	void PerformTraceCheck();

	// Calls the callback
	void NotifyOnHit(const FHitResult& HitResult, UPrimitiveComponent* CollidingComponent, const FGameplayTag& GameplayTag);

public:
	// Delegate called when there was a collision
	UPROPERTY(BlueprintAssignable, Category = "AttackCollision")
	FOnHit OnHit;

	// Native version above, called before BP delegate
	FOnHitNative OnHitNative;

	// Debug Start
#if WITH_EDITORONLY_DATA
public:
	// Debug property exists only with editor 
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackCollision")
	bool bDebug = false;
#endif
	// Debug End
};
