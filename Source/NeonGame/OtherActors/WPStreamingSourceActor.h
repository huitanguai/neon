// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WPStreamingSourceActor.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWorldPartitionStreamingComplete, const FVector&, Location);

UCLASS()
class NEONGAME_API AWPStreamingSourceActor : public AActor
{
	GENERATED_BODY()
public:	
	// Sets default values for this actor's properties
	AWPStreamingSourceActor();

	void SetIsBlockLoading(bool IsBlock);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	void BlockLoadLevel();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ExposeOnSpawn = "true"))
	bool bBlock = true;

	UFUNCTION(Server, Reliable)
	void ServerStreamingComplete();
	void ServerStreamingComplete_Implementation();

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	void OnStreamLoadCompolete();
	TObjectPtr<class UWorldPartitionStreamingSourceComponent> WPStreamingSourceComponent;

	UPROPERTY(BlueprintAssignable, Category = Events)
	FWorldPartitionStreamingComplete OnWPStreamingComplete;
	
};
