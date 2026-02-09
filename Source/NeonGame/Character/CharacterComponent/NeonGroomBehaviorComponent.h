// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/PawnComponent.h"
#include "Engine/DataAsset.h"
#include "NeonGroomBehaviorComponent.generated.h"


class ALyraCharacter;

UCLASS()
class NEONGAME_API UNeonGroomBehaviorDataAsset : public UDataAsset
{
	GENERATED_BODY()
public:

};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonGroomBehaviorComponent : public UPawnComponent
{
	GENERATED_BODY()

public:
	UNeonGroomBehaviorComponent(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void BeginPlay() override;

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UNeonGroomBehaviorDataAsset> GroomBehaviorDataAsset;
private:
	TWeakObjectPtr<ALyraCharacter> CharacterPtr;
};
