// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "NeonCharacterSkeletalMeshComponent.generated.h"

/**
 * 
 */
UCLASS(ClassGroup=(Custom), Blueprintable, meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonCharacterSkeletalMeshComponent : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	UNeonCharacterSkeletalMeshComponent(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void OnChildAttached(USceneComponent* ChildComponent) override;
	virtual void OnChildDetached(USceneComponent* ChildComponent) override;

private:
	void HandleMeshAttachedForMaterialOverride(USceneComponent* ChildComponent);
	void HandleMeshDetachedForMaterialOverride(USceneComponent* ChildComponent);
};
