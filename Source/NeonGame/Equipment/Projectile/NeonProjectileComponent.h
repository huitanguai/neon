// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DataRegistryId.h"
#include "Components/PlayerStateComponent.h"
#include "Kismet/GameplayStaticsTypes.h"
#include "Weapons/NeonShootWeaponInstance.h"
#include "Equipment/Projectile/Data/ProjectileData.h"
#include "Character/CharacterCompHookInterface.h"
#include "NeonProjectileComponent.generated.h"


struct FStreamableHandle;
class ANeonProjectileBase;
class UAbilitySystemComponent;
class ACharacter;
class APlayerState;
class USkeletalMeshComponent;
class UPreviewEffectComponent;
struct FNeonAbilityPreviewParams;


// Homing launch-time spec to reduce scattered fields; legacy fields remain for BP compatibility
USTRUCT(BlueprintType)
struct FHomingSpec
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<AActor> TargetActor = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FName TargetSocket = NAME_None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FVector HomingLocation = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FVector LocalAimOffset = FVector::ZeroVector;

	// Optional launch-time homing strength override
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float InitialHomingAcceleration = 0.f;
};

USTRUCT(BlueprintType)
struct FProjectileLaunchParams
{
	GENERATED_BODY()
	
	FProjectileLaunchParams() = default;
	
	FProjectileLaunchParams(
		const FTransform& InSpawnTransform, 
		const FDataRegistryId& InRegistryId, 
		float InLaunchVelocity,
		UNeonShootWeaponInstance* InWeaponInstance = nullptr,
		float InCustomExplodeDelay = 0.0f,
		float InLaunchGravityOverride = -1.f,
		AActor* InTargetActor = nullptr
		)
		: SpawnTransform(InSpawnTransform)
		, RegistryId(InRegistryId)
		, LaunchVelocity(InLaunchVelocity)
		, WeaponInstance(InWeaponInstance)
		, CustomExplodeDelay(InCustomExplodeDelay)
		, LaunchGravityOverride(InLaunchGravityOverride)
		, TargetActor(InTargetActor)
	{}
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FTransform SpawnTransform;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FDataRegistryId RegistryId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float LaunchVelocity;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<UNeonShootWeaponInstance> WeaponInstance = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	int32 WeaponInstanceLeftBulletNum = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float CustomExplodeDelay = 0.f;

	// 实际的重力值，需要大于0，不支持负重力
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	float LaunchGravityOverride = -1.0f;
	
#pragma region Homing Projectile

	// Consolidated homing spec; fill this and keep legacy fields in sync for older BPs
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FHomingSpec HomingSpec;
	
	// If this is null then it should not be a homing target
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<AActor> TargetActor = nullptr;

	// 弱点中心socket位置, 如果不为空那就会检查怪物身上是否存在挂点，并且多端生成独立的component来追踪弱点位置, 应该改成TargetSocket
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FName WeaknessSocket = NAME_None;

	// 不锁定目标，但是锁定一个位置。
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FVector HomingLocation = FVector::ZeroVector;

	// 瞄准点对于目标的本地偏移值
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FVector LocalAimOffset = FVector::ZeroVector;

	// 同步旧字段到新的 HomingSpec，方便统一读取
	FHomingSpec GetNormalizedHomingSpec() const
	{
		FHomingSpec Out = HomingSpec;
		if (!Out.TargetActor && TargetActor) { Out.TargetActor = TargetActor; }
		if (Out.TargetSocket.IsNone() && !WeaknessSocket.IsNone()) { Out.TargetSocket = WeaknessSocket; }
		if (Out.HomingLocation.IsNearlyZero() && !HomingLocation.IsNearlyZero()) { Out.HomingLocation = HomingLocation; }
		if (Out.LocalAimOffset.IsNearlyZero() && !LocalAimOffset.IsNearlyZero()) { Out.LocalAimOffset = LocalAimOffset; }
		return Out;
	}
	
#pragma endregion 

	UPROPERTY()
	uint64 ProjectileGuid = -1;

	//用武器发射出来的ID 用于服务器验证
	UPROPERTY()
	int32 ShootID = -1;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<UObject> UserData = nullptr;

	// 选择了哪些state需要发送数据。
	/*UPROPERTY(EditAnywhere, meta = (Bitmask, BitmaskEnum="EProjectileStateFlags"))
	int32 StateFlagsToBroadcast;*/
};

// 批量发射导弹时使用的结构体，包括会发生改变的参数
USTRUCT(BlueprintType)
struct FProjectileLaunchDiffParams
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	FTransform SpawnTransform;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<AActor> TargetActor = nullptr;

	// TargetActor死亡后锁定的位置
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FVector HomingLocation = FVector::ZeroVector;
	
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UObject> UserData = nullptr;

	UPROPERTY()
	uint64 ProjectileGuid = -1;
};


UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonProjectileComponent : public UActorComponent,  public ICharacterCompHookInterface
{
	GENERATED_BODY()

public:
	UNeonProjectileComponent(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<UNeonGrenadePathData> PathDataAsset;

	UPROPERTY(EditDefaultsOnly)
	FDataRegistryId CacheRegistryId;

	// Path preview handled by UPreviewEffectComponent (path mode).
	UPROPERTY()
	TWeakObjectPtr<UPreviewEffectComponent> PathPreviewEffectComponent;

	UPROPERTY()
	FVector GrenadeOffset = FVector::ZeroVector;

	bool bShowDebug = false;

	virtual void OnCharacterDeathStart() override;
	virtual void OnCharacterDeathFinished() override;
	virtual void OnCharacterRespawn() override;
	
	void LaunchProjectileImplement(const FProjectileLaunchParams& LaunchParams, ANeonProjectileBase* TargetProjectile);

	UE_DEPRECATED(5.6, "Use PredictLaunchProjectilesBatch instead of PredictLaunchGrenade, because the former will batch RPC")
	UFUNCTION(BlueprintCallable)
	ANeonProjectileBase* PredictLaunchGrenade(UPARAM(ref) FProjectileLaunchParams& LaunchParams);

	UFUNCTION(Server, Reliable)
	void ServerLaunchGrenade(const FProjectileLaunchParams& LaunchParams);

	// 发射一个
	UFUNCTION(NetMulticast, Reliable)
	void MulticastLaunchGrenade(const FProjectileLaunchParams& LaunchParams, bool ByServer = false);

	
	UFUNCTION(Server, Reliable)
	void ServerSpawnAndLaunchReplicatedBatch(const FProjectileLaunchParams& SharedParams, const TArray<FProjectileLaunchDiffParams>& DiffParams = TArray<FProjectileLaunchDiffParams>());
	/*UFUNCTION(NetMulticast, Reliable)
	void MulticastLaunchReplicated(const FProjectileLaunchParams& LaunchParams);*/
	
#pragma region Batch Launch 
	// TODO 代替 PredictLaunchGrenade
	/**
	 * 批量发射导弹
	 * @param SharedParams 共有的参数
	 * @param DiffParams 不同的参数
	 */
	UFUNCTION(BlueprintCallable)
	TArray<ANeonProjectileBase*> PredictLaunchProjectilesBatch(const FProjectileLaunchParams& SharedParams,
	                                                           const TArray<FProjectileLaunchDiffParams>& DiffParams);

	/**
	 * 本地批量发射导弹，不会同步, 支持在技能里面验证，在验证失败时回收所有导弹
	 * @param SharedParams 共有的参数
	 * @param DiffParams 不同的参数，如果不输入的话，自动生成一发SharedParams的导弹
	 */
	UFUNCTION(BlueprintCallable)
	TArray<ANeonProjectileBase*> LocalPredictLaunchProjectilesBatch(const FProjectileLaunchParams& SharedParams,
															   UPARAM(ref) TArray<FProjectileLaunchDiffParams>& DiffParams);

	UFUNCTION(BlueprintCallable)
	void RecycleProjectiles(TArray<ANeonProjectileBase*> Projectiles);

	// 给每一个Projectile设置GUID
	TArray<ANeonProjectileBase*> LaunchProjectilesBatch(const FProjectileLaunchParams& SharedParams,
	                                                         const TArray<FProjectileLaunchDiffParams>& DiffParams);

	/**
	 * 服务器批量发射导弹，会同步
	 * @param SharedParams 共有的参数
	 * @param DiffParams 不同的参数
	 * @param bHasPredictedThisBatch Skip Owner
	 */
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void ServerLaunchProjectilesBatch(const FProjectileLaunchParams& SharedParams, const TArray<FProjectileLaunchDiffParams>& DiffParams, bool bHasPredictedThisBatch);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastLaunchProjectilesBatch(const FProjectileLaunchParams& SharedParams, const TArray<FProjectileLaunchDiffParams>& DiffParams, bool bHasPredictedThisBatch);
#pragma endregion

	FVector GetOffsetAppliedSpawnLocation(const ACharacter* Character, const bool& bNuke) const;
	
	UFUNCTION(BlueprintCallable)
	void EnablePathPrediction(bool bEnable, USkeletalMeshComponent* SkeletalMesh, FName SocketName, FDataRegistryId RegistryId, const FVector& InGrenadeOffset = FVector::ZeroVector, bool ShowDebug = false);

	//更新叠加速度
	UFUNCTION(BlueprintCallable)
	void UpdateRealtimeVelocity(float DeltaVelocity);

	UFUNCTION(BlueprintCallable, Category = "Projectile Display")
	void ShowAttachedProjectileDisplay(TSubclassOf<AActor> DisplayActorClass, FName SocketName);

	void ShowAttachedProjectileDisplay_Internal(TSubclassOf<AActor> DisplayActorClass, FName SocketName);

	UFUNCTION(BlueprintCallable, Category = "Projectile Display")
	void HideAttachedProjectileDisplay();

	void HideAttachedProjectileDisplay_Internal();
	
	// Client Server 都可以调用，会同步, 目前现在服务器爆炸
	void RequestDetonate(ANeonProjectileBase* Projectile, EGrenadeDetonationType DetonationType, FHitResult HitResult);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastRequestDetonate(uint64 ProjectileGuid, EGrenadeDetonationType DetonationType, FHitResult HitResult);

	bool HasAuthority() const;
protected:
#pragma region AttachShow
	UFUNCTION(Server, Reliable)
	void ServerShowAttachedProjectileDisplay(TSubclassOf<AActor> DisplayActorClass, FName SocketName);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastShowAttachedProjectileDisplay(TSubclassOf<AActor> DisplayActorClass, FName SocketName);

	UFUNCTION(Server, Reliable)
	void ServerHideAttachedProjectileDisplay();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastHideAttachedProjectileDisplay();

	UPROPERTY()
	TObjectPtr<AActor> AttachedProjectileDisplayActor_Internal;
#pragma endregion
	
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	UFUNCTION(BlueprintCallable)
	FVector GetDefaultLaunchPoint() const;

private:
	static FRotator GetSpawnRotation(const ACharacter* InInCharacter);

	static void EnsureDiffParamsPresent(TArray<FProjectileLaunchDiffParams>& DiffParams);
	static FProjectileLaunchParams BuildLaunchParamsWithDiff(const FProjectileLaunchParams& SharedParams, const FProjectileLaunchDiffParams& DiffParams);
	
	/** 判断是否为自主代理端 */
	bool OwnerIsLocallyControlled() const;

	/** 获取增量角度 */
	FRotator GetIncrementAngle(FRotator ImpactRotation, float RotatorAngle);

	// Preview effect (path mode) helpers
	bool StartPathPreviewEffect(bool bDebug);
	void StopPathPreviewEffect();
	bool BuildPathPreviewParams(FNeonAbilityPreviewParams& OutParams, bool bDebug) const;

	void SetProjectileDefinition(ANeonProjectileBase* Projectile, FDataRegistryId RegistryId);

	void InitData();

	bool bPathPrediction = false;

	UPROPERTY()
	TWeakObjectPtr<USkeletalMeshComponent> CacheSkeletalMesh;

	UPROPERTY()
	FName CacheSocketName;

	float RealtimeVelocity = 0.f;

	float PreviousOpacity = 0.f;

	// 用于持续累加的角度值
	float AccumulatedAngle = 0.f;

	bool ShouldUseReplicatedProjectile(const FProjectileLaunchParams& LaunchParams) const;
};
