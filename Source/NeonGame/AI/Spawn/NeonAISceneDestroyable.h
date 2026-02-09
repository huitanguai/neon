// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NiagaraActor.h"
#include "Task/LocationActorBase.h"
#include "Delegates/DelegateCombinations.h"
#include "Character/NeonCharacterDefines.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "NeonAISceneDestroyable.generated.h"

class USphereComponent;
class UNiagaraSystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNeonAISceneDestroyableExplosionCall, bool, bIsExplosion);

UCLASS()
class NEONGAME_API ANeonAISceneDestroyable : public ALocationActorBase, public INeonDamageHandlerInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ANeonAISceneDestroyable();

	virtual bool CanWeaponReceiveHitNotify() override
	{
		return true;
	}
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable")
	TObjectPtr<UPrimitiveComponent> PrimitiveComponent;

	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable")
	//TObjectPtr<USphereComponent> SphereComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Destroyable", Replicated, ReplicatedUsing = OnRep_RepNotifyDestroyed)
	uint8 bRepNotifyDestroyed : 1 = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable")
	uint8 bDestroyAfterExplosion : 1 = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable", meta = (ClampMin = "0", UIMin = "0"))
	float Health;
	//护甲等级
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable", meta = (ClampMin = "0", UIMin = "0"))
	int ArmorLevel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Destroyable")
	TObjectPtr<UNiagaraSystem> FX_Explosion;

	UPROPERTY(BlueprintAssignable, Category = "Destroyable")
	FNeonAISceneDestroyableExplosionCall ExplosionCall;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float HealthNow;

public:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UFUNCTION()
	virtual void OnBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	virtual void OnEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	UFUNCTION(BlueprintCallable)
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;
	
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Destroyable")
	FNeonDamageResult K2_OnReceiveDamage(const FNeonDamageContext& DamageContext);
	UFUNCTION()
	virtual void SetExplosion(bool bIsTrue);
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Destroyable")
	void K2_OnSetExplosion(bool bIsTrue);

	//护甲等级是否反弹子弹
	virtual bool IsBodyPartCanBePenetrate(int32 HitLevel, const FName& BoneName) override;
	//护甲等级是否反弹子弹
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Destroyable")
	bool K2_IsBodyPartCanBePenetrate(int32 HitLevel, const FName& BoneName);

protected:
	UFUNCTION()
	virtual void OnRep_RepNotifyDestroyed();

	virtual void Destroyed() override;

protected:
	// 生成 Niagara Actor
	UFUNCTION()
	void SpawnNiagaraEffect();
};
