#pragma once
#include "CoreMinimal.h"
#include "NeonSignificanceTypes.h"
#include "SignificanceManager.h"
#include "System/LyraSignificanceManager.h"
#include "NeonSignificanceManager.generated.h"

USTRUCT(Blueprintable)
struct FNeonSignificanceSpawnDistanceDMPs
{
	GENERATED_BODY()

public:
	FNeonSignificanceSpawnDistanceDMPs()
	{
	}

	FNeonSignificanceSpawnDistanceDMPs(ENeonSignificanceLevel InSignificanceLevel, float InDistanceToViewport) :
		SignificanceLevel(InSignificanceLevel), Distance(InDistanceToViewport)
	{
	}

	/** Significance level for a given Distance */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	ENeonSignificanceLevel SignificanceLevel = ENeonSignificanceLevel::Lowest;

	/** Distance between Viewport and component's owner. Distances of different Significance levels create distance ranges used for the actor significance calculations */
	UPROPERTY(EditDefaultsOnly, Category = Significance)
	float Distance = 0.f;
};

UCLASS()
class UNeonSignificanceManager : public ULyraSignificanceManager
{
	GENERATED_BODY()

	UNeonSignificanceManager();

public:
	
	// Overridable function to update the managed objects' significance
	virtual void Update(TArrayView<const FTransform> InViewpoints) override;

	// Overridable function used to register an object as managed by the significance manager
	virtual void RegisterObject(UObject* Object, FName Tag, FManagedObjectSignificanceFunction SignificanceFunction, EPostSignificanceType InPostSignificanceType = EPostSignificanceType::None, FManagedObjectPostSignificanceFunction InPostSignificanceFunction = nullptr) override;

	// Overridable function used to unregister an object as managed by the significance manager
	virtual void UnregisterObject(UObject* Object) override;
	
	void DumpSignificanceManagedObjects();

	float SpawnActorSignificanceFunction(const FTransform& InSpawnActorTrans);

	UPROPERTY()
	TArray<float> SignificanceEnumToFloats = {100.0f, 75.f, 50.f, 25.f, 0.0f};

	UPROPERTY(EditDefaultsOnly, Category = Significance)
	TArray<FNeonSignificanceSpawnDistanceDMPs> SpawnDistanceParameters = {
		{FNeonSignificanceSpawnDistanceDMPs(ENeonSignificanceLevel::Highest, 1000.0f)},
		{FNeonSignificanceSpawnDistanceDMPs(ENeonSignificanceLevel::High, 3000.0f)},
		{FNeonSignificanceSpawnDistanceDMPs(ENeonSignificanceLevel::Medium, 5000.0f)},
		{FNeonSignificanceSpawnDistanceDMPs(ENeonSignificanceLevel::Low, 5000.0f)},
		{FNeonSignificanceSpawnDistanceDMPs(ENeonSignificanceLevel::Lowest, 8000.0f)}
	};

	/** Helper functions for getting location and setting tick rates */
	FORCEINLINE static FVector GetObjectLocation(FManagedObjectInfo* objInfo) { return GetObjectLocation(objInfo->GetObject()); }
	static FVector GetObjectLocation(UObject* obj);
	FORCEINLINE static void SetObjectTickRate(FManagedObjectInfo* objInfo, float newTickRate) { SetObjectTickRate(objInfo->GetObject(), newTickRate); }
	static void SetObjectTickRate(UObject* obj, float newTickRate);
	FORCEINLINE static void SetObjectTicks(FManagedObjectInfo* objInfo, bool newTicks) { SetObjectTicks(objInfo->GetObject(), newTicks); }
	static void SetObjectTicks(UObject* obj, bool newTicks);
	static void SetObjectLOD(FManagedObjectInfo* objInfo, int32 newLod);

	bool bEnabled = true;

protected:

	UPROPERTY(Transient)
	TArray<TObjectPtr<UNeonSignificanceTickProvider>> TickProviders;

};