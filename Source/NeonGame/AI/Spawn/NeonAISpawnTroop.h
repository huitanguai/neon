// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Volume.h"
#include "NeonAISpawnableInterface.h"
#include "NeonAISpawnFeedInterface.h"
#include "GameplayTagContainer.h"
#include "NeonAISpawnDefines.h"
#include "Components/SplineComponent.h"
#include "NeonAISpawnTroop.generated.h"

class ANeonAIBasePOIActor;
class ANeonAICharacter;

UCLASS(Blueprintable, ClassGroup = AI, config = NeonAI)
class NEONGAME_API ANeonAISpawnTroop : public AActor, public INeonAISpawnableInterface, public INeonAISpawnFeedInterface
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (Categories = "Quest,Spawn"))
	FGameplayTag SpawnableTag;

	FGameplayTag _PrevSpawnableTag;

	//是否被激活状态
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	uint8				bIsActive : 1 = true;

	UPROPERTY()
	TObjectPtr<USplineComponent> SplineComponent;

	//延迟执行时
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Meta = (ClampMin = 0, UIMin = 0))
	float						RandomPointRadiusMin = 0;

	//延迟执行时
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", Meta = (ClampMin = 0, UIMin = 0))
	float						RandomPointRadiusMax = 500;

	DEFINE_MIN_MAX_CHECKER(RandomPointRadiusMin, RandomPointRadiusMax)

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (UIMin = 0, ClampMin = 0, ClampMax = 100))
	float ReadyTime = 3;

public:
	//允许被打死自杀和跳楼等回收了, 回收不影响实际logic
	UPROPERTY(VisibleDefaultsOnly, Category = "Spawn")
	TArray<TWeakObjectPtr<APawn>> TroopCharacters;


private:
	UPROPERTY(Transient)
	TArray<FVector>  SplineOffsetPoints;

	FTimerHandle ReadyTimeTimerHandle;
	float ReadyTimeNow = ReadyTime;

private:
#if WITH_EDITORONLY_DATA

	/** Normal editor sprite. */
	UPROPERTY(EditAnywhere, Category = "Spawn")
	TObjectPtr<class UBillboardComponent> SceneViewSprite;

#endif // WITH_EDITORONLY_DATA

public:	
	// Sets default values for this actor's properties
	ANeonAISpawnTroop(const FObjectInitializer& ObjectInitializer);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
public:	
	// Called every frame
	//virtual void Tick(float DeltaTime) override;

	virtual void PostLoad() override;
protected:
	virtual void InitTroops();

	virtual void ResetTroops();

	virtual void OnDoneTroops();
public:
	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual FVector GetRandomOffsetLocation();

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual FTransform GetPathLocation(int32 PointIndex);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual bool IsEndOfThePath(int32 PointIndex) const;

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual bool AddAICharacter(APawn* Enemy);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual void RemoveAICharacter(APawn* Enemy);

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual bool IsReadyTimeEnd() const;

	UFUNCTION()
	void OnSpawnedAIDead(ACharacter* Character);

	UFUNCTION()
	virtual void OnAICharacterDestroy(AActor* DestroyedActor);

	//+++ 通过 INeonAISpawnableInterface 继承

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual bool IsActive_Implementation() override;

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	virtual void SetActive_Implementation(bool bActive) override;

	UFUNCTION(BlueprintCallable, Category = "Spawn")
	bool K2_IsActive();

	//--- 通过 INeonAISpawnableInterface 继承

	//+++ 通过 INeonAISpawnFeedInterface 继承

	UNeonAISpawnFeedComponent* GetNeonAISpawnFeedComponent() const override;

	//--- 通过 INeonAISpawnFeedInterface 继承

public:


#if WITH_EDITORONLY_DATA

public:
	UPROPERTY(VisibleInstanceOnly, Instanced, Transient, Category = "Spawn")
	TSet<TObjectPtr<ANeonAIBasePOIActor>>	ReferencedPOIActors;

#endif //WITH_EDITORONLY_DATA

#if WITH_EDITOR

public:
	virtual void CheckAssets();

	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	virtual void PushSelectionToProxies() override;

	virtual void DrawReferenceActorsDebugLine();
#endif //WITH_EDITOR
};
