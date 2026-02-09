#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NeonTaskComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonTaskComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeonTaskComponent();
};
