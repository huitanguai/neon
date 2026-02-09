#pragma once

#include "CoreMinimal.h"
#include "Components/StateTreeComponentSchema.h"
#include "NeonTaskComponentSchema.generated.h"

#define UE_API NEONGAME_API

UCLASS(MinimalAPI, BlueprintType, EditInlineNew, CollapseCategories,
	meta = (DisplayName = "Neon Task Component", CommonSchema))
class UNeonTaskComponentSchema : public UStateTreeComponentSchema
{
	GENERATED_BODY()

public:
	UE_API UNeonTaskComponentSchema();

protected:
	virtual void SetContextData(FContextDataSetter& ContextDataSetter, bool bLogErrors) const override;
	virtual void PostLoad() override;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(struct FPropertyChangedChainEvent& PropertyChangedEvent) override;
#endif
};

#undef UE_API
