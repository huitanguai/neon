// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonClientPredictedActorBase.h"
#include "Engine/DataTable.h"
#include "NeonBehaviorProjectileBase.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UNiagaraComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnProjectileHitDelegate);
/**
 *	初始的方向是速度方向，或者初始的速度是0直到速度被设置，之后通过服务器和客户端之间的时间差来预测Replicated Actor初始位置 TODO
 */
UCLASS(Abstract)
class NEONGAME_API ANeonBehaviorProjectileBase : public ANeonClientPredictedActorBase
{
	GENERATED_BODY()
	
public:
	ANeonBehaviorProjectileBase();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

public:
	// Depreciated
	UFUNCTION(BlueprintCallable)
	virtual void LaunchProjectile(const FVector& InDirection, const float InDeltaVelocity = 0.f);
	virtual void LaunchProjectileWithVelocityOverride(const FVector& InDirection, const float OverridenVelocity);
 
	// Temporary function
	UFUNCTION(BlueprintCallable)
	virtual void ProjectileVelocityOverride(const FVector OverridenVelocity);

	// Temporary function
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	virtual void ProjectileVelocityGravityOverride(const FVector OverridenVelocity, const float InGravity);

	// Initialize the projectile with projectile data
	UFUNCTION(BlueprintCallable)
	virtual void InitializeProjectileData();

	void SetHomingTarget(AActor* Target) { HomingTarget = Target; }

	// 当Projectile Hit Event 结束时广播 TODO 结束
	UPROPERTY(BlueprintAssignable, Category="Events")
	FOnProjectileHitDelegate OnProjectileHitDelegate;

	//~ Begin ANeonClientPredictedActorBase
	// Basic implementation
	virtual void GetPredictedTransform_Implementation(const FTransform& InTransform, FTransform& OutTransform, float DelayTime) override;
	//~ End ANeonClientPredictedActorBase

protected:
	// Set in blueprint for display only
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Config|Components")
	TObjectPtr<UStaticMeshComponent> ProjectileMesh;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Config|Components")
	TObjectPtr<USphereComponent> SphereComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Config|Components")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> TrailNiagaraComponent;

	// Projectile Behavior Components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Config|Behavior Components")
	TArray<TScriptInterface<IProjectileBehaviorInterface>> BehaviorComponents;

	// 当前Projectile使用的数据
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config|Projectile")
	FDataTableRowHandle ProjectileDataHandle;

	// TODO Depreciated
	UPROPERTY(VisibleInstanceOnly, BlueprintReadWrite, Category = "Config", meta = (ExposeOnSpawn = true))
	TObjectPtr<AActor> HomingTarget;

#pragma region ProjectileHit
protected:
	// TODO Make private
	// The base implementation that fires a event for blueprint designer, 服务器和客户端都有hit event
	UFUNCTION()
	virtual void OnProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
					  UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
	
protected: // TODO private?
	// Report client TODO validation?
	UFUNCTION(Server, Reliable)
	void Server_ReportHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
	                      UPrimitiveComponent* OtherComp, const FTransform& AdditionalTransform, const FHitResult& Hit);

	// TODO Private?
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_ConfirmHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
	                          UPrimitiveComponent* OtherComp, const FTransform& AdditionalTransform, const FHitResult& Hit);

// Subclasses overriden functions
protected:
	// TODO make a template function and Multicast
	virtual void ServerHandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
	                             UPrimitiveComponent* OtherComp, const FTransform& AdditionalTransform, const FHitResult& Hit);

	// TODO Blueprint native event, Empty Function
	virtual void ClientHandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
	                             UPrimitiveComponent* OtherComp, const FTransform& AdditionalTransform, const FHitResult& Hit)
	{
		
	}

#pragma endregion

	
protected:
	// Ignore collision when spawning
	FTimerHandle ResetCollisionTimerHandle;
	// 有效，但是需要调整时间
	void IgnoreInstigatorCollisionTemporarily(const float Delay = 1.f);
	void ResetInstigatorCollision();
	// 可能用不到
	void IgnoreActorCollisionPermanently(AActor* OtherActor);
	
	// TODO Do that in BlueprintLibrary
	virtual void SetLaunchEffectAndSound();

	// Multicast one behavior component
	UFUNCTION(NetMulticast, Reliable)
	virtual void Multicast_TriggerBehaviorComponent(const TScriptInterface<IProjectileBehaviorInterface>& BehaviorComponent);

private:
	UFUNCTION()
	void OnRep_ProjectileVelocity();

	UFUNCTION()
	void OnRep_ProjectileGravityScale();

private:	
	// Velocity should be set in the BeginPlay according to the actor's current rotation
	// Replicate projectile velocity(initial data) to clients to prevent jerky projectile movement
	UPROPERTY(ReplicatedUsing = OnRep_ProjectileVelocity)
	FVector ProjectileVelocity;

	UPROPERTY(ReplicatedUsing = OnRep_ProjectileGravityScale)
	float ProjectileGravityScale;

	UPROPERTY()
	int32 WhizzSoundPlayingID = AK_INVALID_PLAYING_ID;
	
	FTimerHandle DestroyTimerHandle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Config", meta = (AllowPrivateAccess = "true"))
	float DestroyDelayTime = 1.5f;

	void DelayedDestroy();
};
