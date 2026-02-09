#pragma once

#include "ActorPooling/NeonActorPoolInterface.h"
#include "Blueprint/StateTreeTaskBlueprintBase.h"
#include "Components/StateTreeComponent.h"
#include "NeonAIStateTreeComponent.generated.h"

// 与行为树一起共存于Controller上会导致BrainComponent的初始化出现问题，因此考虑放在Pawn上
UCLASS(Blueprintable, BlueprintType)
class UNeonAIStateTreeComponent : public UStateTreeComponent
{
	GENERATED_BODY()

public:
	UNeonAIStateTreeComponent();

	virtual void InitializeComponent() override;
	virtual void UninitializeComponent() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void StartLogic() override;
	virtual EAILogicResuming::Type ResumeLogic(const FString& Reason) override;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    bool IsOwnerPawnAlive() const;
protected:
	
};
