#pragma once

#include "ActorPooling/NeonActorPoolInterface.h"
#include "AI/Component/NeonAIBehaviorTreeBaseComponent.h"
#include "NeonAIBehaviorTreeComponent.generated.h"

UCLASS(ClassGroup = NeonAI, meta = (BlueprintSpawnableComponent))
class UNeonAIBehaviorTreeComponent : public UNeonAIBehaviorTreeBaseComponent, public INeonObjectPoolInterface
{
	GENERATED_BODY()

public:
	virtual void StartLogic() override;
	virtual EAILogicResuming::Type ResumeLogic(const FString& Reason) override;
	// virtual void StopLogic(const FString& Reason) override;
	// virtual void PauseLogic(const FString& Reason) override;

protected:
	virtual void InitializeComponent() override;
	virtual void UninitializeComponent() override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
	virtual void PrepareForGame(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
	virtual void PrepareForPooling(const ENeonPoolingRequestType PoolingRequestType = ENeonPoolingRequestType::Authority) override;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	bool IsOwnerPawnAlive() const;

	UFUNCTION(BlueprintNativeEvent)
	void UpdateBlackboard(float DeltaTime);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UpdateBlackboardTargetInfo();

	UFUNCTION()
	void OnOwnerPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

private:
	UPROPERTY(Transient)
	TObjectPtr<APawn> ControlledPawn;
};
