// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Character/NeonCharacterDefines.h"
#include "LocationActorSubsystem.h"
#include "LocationActorBase.generated.h"

UCLASS(BlueprintType)
class NEONGAME_API ALocationActorBase : public AActor, public ILocationActorIdInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	ALocationActorBase();

	// ILocationActorIdInterface
	UFUNCTION(BlueprintCallable)
	virtual int32 GetActorLocationId() const override;

	UFUNCTION(BlueprintCallable)
	virtual int64 GetActorLocationInstanceId() const override;

	virtual void SetLocationId(int32 NewLocationId) override;

	UFUNCTION(BlueprintCallable)
	virtual bool ResetLocationId(int32 NewLocationId) override;
	// ~ILocationActorIdInterface

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Location")
	TObjectPtr<ULocationActorRegisterComponent> LocationRegisterComponent;

	/** Task Object ID */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "task")
	int32 ActorId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "task")
	bool bTaskEnable = true;
};

USTRUCT(BlueprintType)
struct FLyraLocationActorBaseParam
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<ALocationActorBase> Target;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FNeonDamageContext DamageContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Msg;

	UPROPERTY(BlueprintReadWrite, Category = Gameplay)
	FGameplayTag Verb;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 IntPram;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> ActorTarget;
};
