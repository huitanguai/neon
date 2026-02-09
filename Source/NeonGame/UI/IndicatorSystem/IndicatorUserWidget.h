#pragma once

#include "Blueprint/UserWidget.h"
#include "UI/IndicatorSystem/IActorIndicatorWidget.h"
#include "IndicatorUserWidget.generated.h"

class UIndicatorDescriptor;

UCLASS(Blueprintable)
class UIndicatorUserWidget : public UUserWidget, public IIndicatorWidgetInterface
{
	GENERATED_BODY()

	/*
	 * ---------------注意----------------
	 * IndicatorSystem使用的是UserWidgetPool来存储创建出的相关UI(可以查看SActorCanvas::AddIndicatorForEntry方法)
	 * 所以有可能出现因为动画等原因造成的表现问题，比如透明度不正常
	 * 建议手动处理动画相关，或者后续将此系统更改为不使用UserWidgetPool
	 */
	
	
public:
	UIndicatorUserWidget(const FObjectInitializer& ObjectInitializer);

	virtual void BindIndicator_Implementation(UIndicatorDescriptor* Indicator) override;

	virtual void UnbindIndicator_Implementation(const UIndicatorDescriptor* Indicator) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Indicator")
	void BindIndicator(UIndicatorDescriptor* Indicator);

	UFUNCTION(BlueprintImplementableEvent, Category = "Indicator")
	void UnbindIndicator(const UIndicatorDescriptor* Indicator);
};
