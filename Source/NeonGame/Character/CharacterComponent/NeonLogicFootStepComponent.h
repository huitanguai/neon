// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/PawnComponent.h"
#include "NeonLogicFootStepComponent.generated.h"

class UNeonLogicFootStepData;
class ALyraCharacter;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonLogicFootStepComponent : public UPawnComponent
{
	GENERATED_BODY()

public:
	UNeonLogicFootStepComponent(const FObjectInitializer& ObjectInitializer);

protected:
	
	virtual void BeginPlay() override;
	bool CheckFootStepCondition() const;

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UNeonLogicFootStepData> FootStepData;
private:
	TWeakObjectPtr<ALyraCharacter> CharacterPtr;

	void PlayFootstepSound();

	float AccumulatedTime;
};
