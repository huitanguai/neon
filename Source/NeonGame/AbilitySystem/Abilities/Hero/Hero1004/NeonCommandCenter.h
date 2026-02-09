// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/Actor/NeonAIActor.h"
#include "Destroyable/SceneDestroyable.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "NeonCommandCenter.generated.h"

class USkeletalMesh;

USTRUCT(BlueprintType)
struct FNeonCCBuffData
{
	GENERATED_BODY()
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float DamageBonus = 0.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float RegenPerSec = 0.f;
};

/**
 * 
 */
UCLASS()
class NEONGAME_API ANeonCommandCenter : public ANeonAIActor, public INeonDamageHandlerInterface
{
	GENERATED_BODY()
	
public:	
	ANeonCommandCenter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintImplementableEvent)
	bool IsCommandCenterActive() const;

#pragma region INeonDamageHandlerInterface

public:
	//~INeonDamageHandlerInterface interface
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;

	virtual bool IsAlive() const override;
	//~End of INeonDamageHandlerInterface interface

	UFUNCTION(BlueprintImplementableEvent)
	bool IsAliveAS() const;
	
protected:
	UFUNCTION(BlueprintImplementableEvent)
	void OnServerDestroyed();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Damage", meta = (ClampMin = "0"))
	float MaxHP = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Damage")
	float TimeToDestroy = 5.f;

	UPROPERTY(BlueprintReadWrite)
	float CurHP = 0.f;
#pragma endregion

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Command Center")
	TObjectPtr<USkeletalMeshComponent> SKMComponent;
};
