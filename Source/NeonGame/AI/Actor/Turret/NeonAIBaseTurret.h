// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/Actor/NeonAIActorWithAbilities.h"
#include "Base/Events/NeonAnimNotifyState_MeleeTrace.h"
#include "NeonAIBaseTurret.generated.h"

class USceneComponent;
class UShapeComponent;

UCLASS()
class NEONGAME_API ANeonAIBaseTurret : public ANeonAIActorWithAbilities
{
	GENERATED_BODY()

public:
	ANeonAIBaseTurret();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

public:
	//最大射程
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="TurretConfig")
	float MaxRadius = 2000.f;

	//炮台转向速度
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category="TurretConfig")
	float SteeringSpeed = 200.f;

	//开火容忍角度
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="TurretConfig")
	float OpenFireTolerance = 1.f;

	//停火容忍角度
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="TurretConfig")
	float StopFireTolerance = 5.f;

	//开火间隔
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="TurretConfig")
	float OpenFireInterval = 0.05f;

	//检测间隔
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category="TurretConfig")
	float TraceInterval = 0.25f;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category="TurretConfig")
	FGameplayTagContainer TagsToIgnore;

	//检测ProfileName
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="TurretConfig", meta=(GetOptions=GetCollisionProfileNames))
	FName TraceProfileName;


	//Debug用
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="TurretConfig|Debug")
	FLinearColor TraceColor = FLinearColor::Red;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="TurretConfig|Debug")
	FLinearColor TraceHitColor = FLinearColor::Green;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="TurretConfig|Debug")
	float DrawTime = 5.0f;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="TurretConfig|Debug")
	TEnumAsByte<EDrawDebugTrace::Type> DrawDebugType = EDrawDebugTrace::None;

private:
	UPROPERTY(Replicated, ReplicatedUsing=OnRep_TargetComponent)
	TObjectPtr<USceneComponent> TargetComponent;

	UPROPERTY(Replicated, ReplicatedUsing=OnRep_MuzzleRotation)
	FRotator MuzzleRotation;

	UPROPERTY(Replicated, ReplicatedUsing=OnRep_IsFiring)
	bool IsFiring = false;

protected:
	UPROPERTY()
	FTimerHandle FindEnemiesTimerHandle;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> ActorsToIgnore;

	UPROPERTY()
	FRotator ExpectRotation;

	FTimerHandle OpenFireTimerHandle;

public:
	UFUNCTION(BlueprintCallable)
	void SetNewTargetComponent(USceneComponent* NewTarget);

	UFUNCTION(BlueprintNativeEvent)
	void OnTargetComponentUpdate(USceneComponent* NewTarget);

	UFUNCTION(BlueprintNativeEvent)
	bool CanOpenFire();

	UFUNCTION(BlueprintNativeEvent)
	void StartOpenFire(AActor* TargetActor, USceneComponent* TargetComp);

	UFUNCTION(BlueprintNativeEvent)
	void OpenFireLoop();

	UFUNCTION(BlueprintNativeEvent)
	void StopOpenFire();

	UFUNCTION(BlueprintPure, BlueprintImplementableEvent)
	USceneComponent* GetTurretHeadComponent();

	UFUNCTION(BlueprintPure, BlueprintImplementableEvent)
	UShapeComponent* GetEnemyDetectionComponent();

	UFUNCTION(BlueprintPure, BlueprintImplementableEvent)
	USceneComponent* GetMuzzleComponent();

	UFUNCTION(BlueprintCallable)
	bool IsEnemies(AActor* Target);

	UFUNCTION(BlueprintPure)
	USceneComponent* GetTargetComponent();

	UFUNCTION(BlueprintAuthorityOnly, BlueprintCallable)
	void SetIsFiring(bool Value);

protected:
	UFUNCTION()
	virtual void OnRep_TargetComponent();

	UFUNCTION()
	virtual void OnRep_MuzzleRotation();

	UFUNCTION()
	virtual void OnRep_IsFiring();

	UFUNCTION()
	virtual void FindEnemiesTimer();

private:
#if WITH_EDITOR
	UFUNCTION()
	static TArray<FName> GetCollisionProfileNames();
#endif
};
