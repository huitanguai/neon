#pragma once
#include "CoreMinimal.h"
#include "NeonSignificanceComponent.h"
#include "NeonAISignificanceComponent.generated.h"

UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class UNeonAISignificanceComponent : public UNeonSignificanceComponent
{
	GENERATED_BODY()

public:
	UNeonAISignificanceComponent();

protected:
	virtual float SignificanceFunction(USignificanceManager::FManagedObjectInfo* ObjectInfo, const FTransform& Viewpoint) override;
	
	virtual void OptimizeTickSignificance(float TickInterval, float StrongTickInterval) override;
	
	virtual void OptimizeComponentTick(UActorComponent* InSceneComponent, float InTickInterval, bool bApplyImmediately = true) const override;
	
	virtual void OptimizeMovementComponent(ENeonSignificanceLevel SignificanceLevel) const override;
	
	virtual bool IsOwnerStill() const override;
	
	void OptimizeBrainComponent(UBrainComponent* BrainComponent) const;

	void OptimizeHatredComponent(UNeonAIHatredComponent* HatredComponent) const;

	UPROPERTY(EditDefaultsOnly, EditFixedSize, Category = Significance)
	TArray<FNeonSignificanceOptimizedActorParameters> OptimizedBrainParameters = {
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Highest, 0.0f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::High, 0.033f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Medium, 0.1f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Low, 0.5f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Lowest, 1.0f)}
	};
	
	UPROPERTY(EditDefaultsOnly, EditFixedSize, Category = Significance)
	TArray<FNeonSignificanceOptimizedActorParameters> OptimizedHatredParameters = {
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Highest, 0.0f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::High, 0.033f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Medium, 0.1f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Low, 0.5f)},
		{FNeonSignificanceOptimizedActorParameters(ENeonSignificanceLevel::Lowest, 1.0f)}
	};

	mutable uint8 bHasPausedBrain : 1 = false;
};
