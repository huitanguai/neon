// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/Actor/NeonAIActor.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "NeonBarrier.generated.h"

class USkeletalMeshComponent;

/**
 * Very Similar To NeonCommandCenter, should refactor
 */
UCLASS()
class NEONGAME_API ANeonBarrier : public ANeonAIActor, public INeonDamageHandlerInterface
{
	GENERATED_BODY()
	
public:
	ANeonBarrier();

#pragma region INeonDamageHandlerInterface

public:
	//~INeonDamageHandlerInterface interface
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;

	virtual bool IsAlive() const override;
	//~End of INeonDamageHandlerInterface interface

	// Not Used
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
};
