#pragma once
#include "NeonReticleWidgetBase.h"
#include "NeonRocketWeaponReticleWidget.generated.h"

class UVerticalBox;

UCLASS(BlueprintType, Blueprintable)
class  UNeonRocketWeaponReticleWidget : public UNeonReticleWidgetBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Neon|Widget")
	void CalculateRulerLineAngle();

	virtual void NativeConstruct() override;


	
	UPROPERTY(BlueprintReadWrite,meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> RulerLineVerticaBox;

	float BaseRange = 0.f;

	

	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	TArray<float> RulerLineAddRange;

	UPROPERTY()
	TArray<float> RulerLinePreAddPaddingTop;

};
