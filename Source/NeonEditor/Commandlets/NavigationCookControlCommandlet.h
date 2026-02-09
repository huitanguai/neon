// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "NavigationCookControlCommandlet.generated.h"

/**
 *
 */
UCLASS()
class NEONEDITOR_API UNavigationCookControlCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UNavigationCookControlCommandlet();

	// Begin UCommandlet Interface
	virtual int32 Main(const FString& Params) override;
	// End UCommandlet Interface

	static void WorldPartitionLoopActorsOfTypeSet(const UWorld* World, const TSet<UClass*>& ActorTypes, const TFunctionRef<bool(AActor*)>& OnActor);

};
