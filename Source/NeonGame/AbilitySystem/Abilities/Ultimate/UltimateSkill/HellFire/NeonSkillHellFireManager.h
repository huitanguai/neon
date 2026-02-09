// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonSkillHellFireManager.generated.h"

class UAkAudioEvent;

UCLASS()
class NEONGAME_API ANeonSkillHellFireManager : public AActor
{
	GENERATED_BODY()

public:
	ANeonSkillHellFireManager();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(BlueprintCallable,NetMulticast, Reliable)
	void MulticastPlayHellFireLaunchAudioEvent(const FVector& Location);

public:
	/** 地狱火发射音频事件 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Config|HellFire")
	TObjectPtr<UAkAudioEvent> HellFireLaunchAudioEvent;
};
