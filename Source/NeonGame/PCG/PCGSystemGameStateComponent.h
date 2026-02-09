#pragma once

#include "CoreMinimal.h"
#include "Components/GameStateComponent.h"
#include "PCGSystemGameStateComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UPCGSystemGameStateComponent : public UGameStateComponent
{
	GENERATED_BODY()

public:
	UPCGSystemGameStateComponent();

	virtual void InitializeComponent() override;

	UFUNCTION(BlueprintImplementableEvent)
	void BP_InitializeComponent();
};
