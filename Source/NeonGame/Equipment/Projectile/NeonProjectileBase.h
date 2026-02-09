// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <AK/SoundEngine/Common/AkTypes.h>

#include "CoreMinimal.h"
#include "DataRegistryId.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "Data/ProjectileData.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "Equipment/Projectile/Fragments/ProjectileFragment.h"
#include "Equipment/Projectile/Data/ProjectileDefinition.h"
#include "Item/ItemData.h"
#include "NeonProjectileBase.generated.h"

class UNeonProjectileMovementComponent;
struct FProjectileLaunchParams;
struct FDataRegistryAcquireResult;
class UNeonShootWeaponInstance;
class USphereComponent;
class UStaticMeshComponent;
class UNiagaraComponent;
class UProjectileDefinition;
class UProjectileFragment;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnGrenadeExplodedSignature, ANeonProjectileBase*, InGrenade,
                                              const FVector&, ExplodedLocation, const FRotator&, ExplodedRotation,
                                              EGrenadeDetonationType, DetonationType, const FHitResult&, HitResult);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnProjectileBounceDelegate, ANeonProjectileBase*, Projectile,
	const FHitResult&, ImpactResult, const FVector&, ImpactVelocity);

DECLARE_EVENT_TwoParams(ANeonProjectileBase, FGrenadeTickEvent, ANeonProjectileBase*, float);

DECLARE_DELEGATE_OneParam(FProjectileDataLoadedDelegate, bool);

UCLASS()
class NEONGAME_API ANeonProjectileBase : public AActor
{
	GENERATED_BODY()

public:
	ANeonProjectileBase();
	void InitPerspective();

	/**
	  * 投掷物发射接口
	  * DeltaVelocity: 发射速度叠加值 
	 */
	void LaunchProjectile(const FProjectileLaunchParams& LaunchParams);

	void SetCustomData(const FDataRegistryId& RegistryId, const FProjectileDataLoadedDelegate& OnDataLoaded = FProjectileDataLoadedDelegate());
	
	// 设置投掷物定义
	UFUNCTION(BlueprintCallable, Category = "Projectile|Definition")
	void SetProjectileDefinition(TSubclassOf<UProjectileDefinition> InProjectileDefinition);
	
	// 获取投掷物定义
	UFUNCTION(BlueprintPure, Category = "Projectile|Definition")
	TSubclassOf<UProjectileDefinition> GetProjectileDefinition() const { return ProjectileDefinitionClass; }
	
	// 获取投掷物数据
	UFUNCTION(BlueprintPure, Category = "Projectile|Data")
	const FProjectileData& GetProjectileData() const { return ProjectileData; }
	
	// 为Fragment提供的辅助方法
	void SetNiagaraTrailComponent(UNiagaraComponent* InTrailComponent) { TrailNiagaraComponent = InTrailComponent; }
	
	UNiagaraComponent* GetNiagaraTrailComponent() const { return TrailNiagaraComponent; }
	
	void SetWhizzSoundID(int32 InSoundID) { WhizzSoundPlayingID = InSoundID; }
	
	int32 GetWhizzSoundID() const { return WhizzSoundPlayingID; }

	// 重写！
	virtual void RecycleProjectile();

	// 为爆炸时机Fragment提供的辅助方法
	void SetDetonationTimerHandle(FTimerHandle InTimerHandle) { DetonationTimerHandle = InTimerHandle; }
	
	FTimerHandle GetDetonationTimerHandle() const { return DetonationTimerHandle; }
	
	void SetFallbackTimerHandle(FTimerHandle InTimerHandle) { FallbackTimerHandle = InTimerHandle; }
	
	int32 IncrementImpactCount() { return ++ImpactCount; }

	// TODO 没有同步
	void InternalDetonate(EGrenadeDetonationType DetonationType, FHitResult HitResult);

	void SetRotationSimulate(bool bInSimulate) { bShouldSimulateRotation = bInSimulate; }

	bool bIsLoadingData = false;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> GrenadeMesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> CollisionSphere;
	
	TWeakObjectPtr<UNeonShootWeaponInstance> WeaponInstance;

	/** 投掷物爆炸事件 */
	UPROPERTY(BlueprintAssignable)
	FOnGrenadeExplodedSignature OnExploded;

	UPROPERTY(BlueprintAssignable)
	FOnProjectileBounceDelegate OnBounce;

	bool bActive = false;

	void SetActive(bool bInActive) { bActive = bInActive; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNeonProjectileMovementComponent> ProjectileMovement;

	void SetProjectileGuid(uint64 InProjectileGUID)
	{
		ProjectileGuid = InProjectileGUID;
	}
	
	uint64 GetProjectileGuid() const
	{
		return ProjectileGuid;
	}

	void ResetProjectileGuid()
	{
		ProjectileGuid = -1;
	}
	
	FGrenadeTickEvent OnGrenadeTickEvent;

	void SetProjectileShootID(int32 InShootID)
	{
		ShootID = InShootID;
	}
	
	int32 GetProjectileShootID() const
	{
		return ShootID;
	}

	UFUNCTION(BlueprintCallable)
	void ActivateProjectile();

	UFUNCTION(BlueprintCallable)
	void DeactivateProjectile();

	void ResetAttachment();

	UFUNCTION(BlueprintCallable, Category = "Collision")
	void SetProjectileIgnoreActorWhenMoving(AActor* Actor, bool bShouldIgnore);

	UFUNCTION(BlueprintCallable, Category="Collision")	
	void SetProjectileCollisionProfileName(FName InCollisionProfileName, bool bUpdateOverlaps=true);

	/** Get the collision profile name */
	UFUNCTION(BlueprintPure, Category="Collision")
	FName GetProjectileCollisionProfileName() const;
	
	FDataRegistryId ProjectileRegistryId;

	UFUNCTION(BlueprintPure, BlueprintCallable)
	float GetFlyDistance() const;

	void SetShouldReturnPhysicalMaterial(bool bInShouldReturnPhysicalMaterial);

	UPROPERTY(Transient)
	int32 CurJumpCount = 0;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> LastJumpActor;

	UPROPERTY(Transient)
	TSet<TWeakObjectPtr<AActor>> MoveIgnoreActors;
	
	UPROPERTY(Transient)
	bool bIsJumpProjectile = false;

	void NotifyJumpProjectile(bool bBlock) const;
	
protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void RotationSimulate(float DeltaTime);

	void AccumulateDistance();


	virtual void Tick(float DeltaTime) override;

	virtual void BeginDestroy() override;
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	UPROPERTY()
	TSubclassOf<UProjectileDefinition> ProjectileDefinitionClass;

	uint64 ProjectileGuid = -1;

	int32 ShootID = -1;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UProjectileFragment>> InstancedFragments;

	void ApplyProjectileDefinition();
	
private:
	UPROPERTY()
	FTimerHandle DetonationTimerHandle;

	UPROPERTY()
	FTimerHandle FallbackTimerHandle;
	
	UPROPERTY()
	FTimerHandle TrailTimerHandle;

	UFUNCTION()
	void OnProjectileStop(const FHitResult& HitResult);

	UFUNCTION()
	void OnProjectileBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity);
	
	UFUNCTION()
	void OnTrailTimerComplete();
	
	void DetonateEffect();

	void Detonate(EGrenadeDetonationType DetonationType, const FHitResult& HitResult);
	
	UPROPERTY()
	FProjectileData ProjectileData;

	// Optional per-instance item data associated with this projectile (e.g., for UI/icon usage).
	UPROPERTY()
	FItemData ProjectileItemData;
	
	UPROPERTY()
	TObjectPtr<UNiagaraComponent> TrailNiagaraComponent;
	
	static bool bDebugTrace;

	bool bDetonate = true;
	
	float CurrentSpinAngle = 0.0f;

	FRotator InitialBaseRotation;

	bool bShouldSimulateRotation = true;
	
	
	UPROPERTY()
	FVector LastLocation = FVector::ZeroVector;
	
	UPROPERTY()
	float CurDistance = 0.0f;

#if !UE_BUILD_SHIPPING
	static FAutoConsoleCommand DebugTraceCommand;
	static void ToggleDebugTrace(const TArray<FString>& Args);
#endif

	int32 ImpactCount = 0;
	
	/** 清除挂载于投掷物上的特效组件 */
	void CleanAllNiagaraComponents();

	// 用于绘制debug信息
	float BeginServerTime;

	UPROPERTY()
	int32 WhizzSoundPlayingID = AK_INVALID_PLAYING_ID;
	
	void OnProjectileDataAcquired(const FDataRegistryAcquireResult& Result, FProjectileDataLoadedDelegate OnDataLoaded);
	
	void ApplyProjectileData(const FProjectileData* Data, const FDataRegistryId& RegistryId);
	
public:
	// 添加定时器管理函数
	void StartDetonationTimer(float Delay, EGrenadeDetonationType DetonationType, const FHitResult& HitResult = FHitResult());
	void StartFallbackTimer();

	FItemData GetProjectileItemData() { return ProjectileItemData; }
	void SetProjectileItemData(FItemData InItemData) { ProjectileItemData = InItemData; }

	// Should return a const fragment
	template<typename T>
	const T* FindProjectileFragmentByClass() const
	{
		static_assert(TIsDerivedFrom<T, UProjectileFragment>::IsDerived, "T must derive from UProjectileFragment");
		if (!ProjectileDefinitionClass)
		{
			return nullptr;
		}
		TArray<TObjectPtr<UProjectileFragment>> Fragments = GetDefault<UProjectileDefinition>(ProjectileDefinitionClass)->Fragments;
		for (UProjectileFragment* Fragment : Fragments)
		{
			if (Fragment && Fragment->IsA(T::StaticClass()))
			{
				return Cast<T>(Fragment);
			}
		}
		return nullptr;
	}
};
