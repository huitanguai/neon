// Copyright 2024 Lazy Marmot Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SkelotWorldBase.h"
#include "Engine/World.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "NeonSkelotInitSubsystem.generated.h"

class ANeonAISpawnHiveActor;

UENUM(BlueprintType)
enum class ESkUnitState : uint8
{
	EUS_Alive,
	EUS_Destroyed,
};

USTRUCT(BlueprintType)
struct FSkelotWorkerUnit
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere)
	FSkelotInstanceHandle Handle;
	
	UPROPERTY(EditAnywhere)
	int32 CurActionId = -1;
	
	UPROPERTY(EditAnywhere)
	int32 TypeIdx = -1;
	
	UPROPERTY(EditAnywhere)
	float ActionFinishTime = 0;
	
	UPROPERTY(EditAnywhere)
	FVector Target = FVector::ZeroVector;
	
	UPROPERTY(EditAnywhere)
	ESkUnitState UnitState = ESkUnitState::EUS_Alive;
};

UCLASS(Blueprintable)
class NEONGAME_API UNeonSkelotInitSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	void Initialize(FSubsystemCollectionBase& Collection) override;
	void Deinitialize() override;
	
	TSparseArray<FSkelotWorkerUnit> Units;

	TArray<FSkelotInstanceHandle> CloseInstances;

	UFUNCTION(BlueprintCallable)
	int32 GetNumUnits() const { return Units.Num();}
	
	void SKMComponentToSkelot(FSkelotInstanceHandle H);
	
	void SkelotToSKMComponent(FSkelotInstanceHandle H);

	void FindCloseInstances();

	UFUNCTION(BlueprintPure, Category="Neon|Skelot")
	static UNeonSkelotInitSubsystem* GetSkelotInitSubsystem(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category="Skelot|Instance", meta=(WorldContext="WorldContextObject", AutoCreateRefTerm = "Transform"))
	FSkelotInstanceHandle CreateInstance(const UObject* WorldContextObject, const FTransform& Transform, USkelotRenderParams* RenderParams, UObject* UserObject);

	UFUNCTION(BlueprintCallable, Category="Skelot|Instance", meta=(WorldContext="WorldContextObject"))
	void DestroyInstance(const UObject* WorldContextObject, FSkelotInstanceHandle Handle, UObject* UserObject);

	UFUNCTION(BlueprintPure, Category="Skelot|Instance")
	ANeonAISpawnHiveActor* GetHiveActorByHandle(const UObject* WorldContextObject, FSkelotInstanceHandle Handle) const;

	UFUNCTION(BlueprintCallable, Category="Skelot|Instance")
	void CleanupInvalidInstances();
private:
	void HandlePostWorldInitialization(UWorld* World, const UWorld::InitializationValues IVS);

	FDelegateHandle PostWorldInitHandle;

	UPROPERTY()
	TMap<FSkelotInstanceHandle, TWeakObjectPtr<ANeonAISpawnHiveActor>> SkelotHiveInstances;
};
