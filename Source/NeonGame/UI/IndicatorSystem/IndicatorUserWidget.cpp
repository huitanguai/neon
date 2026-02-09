#include "IndicatorUserWidget.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(IndicatorUserWidget)

UIndicatorUserWidget::UIndicatorUserWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	
}

void UIndicatorUserWidget::BindIndicator_Implementation(UIndicatorDescriptor* Indicator)
{
	BindIndicator(Indicator);
}

void UIndicatorUserWidget::UnbindIndicator_Implementation(const UIndicatorDescriptor* Indicator)
{
	UnbindIndicator(Indicator);
}

