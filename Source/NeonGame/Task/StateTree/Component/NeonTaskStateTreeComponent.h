#pragma once

#include "CoreMinimal.h"
#include "Components/StateTreeComponent.h"
#include "NeonTaskStateTreeComponent.generated.h"

UCLASS(MinimalAPI, Blueprintable, ClassGroup = AI, HideCategories = (Activation, Collision),
	meta = (BlueprintSpawnableComponent))
class UNeonTaskStateTreeComponent : public UStateTreeComponent
{
	GENERATED_BODY()

public:
	UNeonTaskStateTreeComponent();

	virtual TSubclassOf<UStateTreeSchema> GetSchema() const override;
};
