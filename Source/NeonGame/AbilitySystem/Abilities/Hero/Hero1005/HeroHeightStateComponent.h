// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
/*#include "Components/ActorComponent.h"*/
#include "Components/PawnComponent.h"
#include "HeroHeightStateComponent.generated.h"


class USlowDescentDataAsset;
class ACharacter;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UHeroHeightStateComponent : public UPawnComponent
{
	GENERATED_BODY()

public:
	
	UHeroHeightStateComponent(const FObjectInitializer& ObjectInitializer);

protected:
	
	virtual void BeginPlay() override;
	
public:
	
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable)
	float TraceHeroHeight();


	
	UFUNCTION()
	void SlowFallingSet();

	
	
protected:

	UPROPERTY()
	TObjectPtr<ACharacter> CompOwner = nullptr;
	


	UPROPERTY(EditDefaultsOnly,Category = "Config")
	TObjectPtr<USlowDescentDataAsset> SlowDescentDataAsset;
	
private:
	
	//校验高度（已弃用）
	UFUNCTION(Server, Reliable)
	void Server_RequestHeightValidation();
	
	bool bWasSpaceBarDownLastFrame = false;

	UPROPERTY()
	TObjectPtr<APlayerController> OwningPlayerController;

	
};
