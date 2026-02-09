// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonBurnBuff.h"
#include "NeonPoisonBuff.generated.h"


class UProjectileFragment_AOEBuff;
/**
 * 
 */
UCLASS()
class UNeonPoisonBuff : public UNeonBurnBuff
{
	GENERATED_BODY()

public:
	virtual void OnBuffApplied(FBuffContext* Context) override;
	virtual void OnBuffRemoved(FBuffContext* Context) override;
	virtual void BeginDestroy() override;
protected:
	bool CanCough() const;

	bool CanPlayPoisonScreenEffect() const;
	
	void PlayCough();

	void ClearHandle();

	float GetCoughTime() const;

	FTimerHandle CoughTimerHandle;

	// 毒气手雷Buff额外的Context
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	float CoughTickTime = 1.f;

	// 毒气手雷Buff额外的Context
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TSoftObjectPtr<UAkAudioEvent> CoughSound;
};
