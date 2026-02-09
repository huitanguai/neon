// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ReplicatedActorComponent.generated.h"


// Replicated actor component for Script usage
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NEONGAME_API UReplicatedActorComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UReplicatedActorComponent();

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
		
	
};
