// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonPrimaryGameLayout.h"
#include "GameModes/LyraExperienceManagerComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameplayTagContainer.h"
#include "Components/Widget.h"
#include "Components/PanelWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"

void UNeonPrimaryGameLayout::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

void UNeonPrimaryGameLayout::NativeConstruct()
{
	Super::NativeConstruct();
	
}

void UNeonPrimaryGameLayout::CreatContainerInLayers(const FGameplayTag& LayerID, int32 ZOrder)
{
	if (IsValid(GetLayerWidget(LayerID))) return;

	//UCommonActivatableWidgetStack* ContainerStack = NewObject<UCommonActivatableWidgetStack>(this);
	UCommonActivatableWidgetStack* ContainerStack = WidgetTree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass());
	UPanelWidget* Panelwidget = FindHighestPanelWidget();
	if (!IsValid(Panelwidget)) return;
	Panelwidget->AddChild(ContainerStack);
	
	UCanvasPanelSlot* SlotCanvas = UWidgetLayoutLibrary::SlotAsCanvasSlot(ContainerStack);

	if (IsValid(SlotCanvas))
	{
		FAnchors Anchors{ 0.f, 0.f, 1.f, 1.f };
		SlotCanvas->SetAnchors(Anchors);

		FMargin Margin{ 0.f };
		SlotCanvas->SetOffsets(Margin);

		SlotCanvas->SetZOrder(ZOrder);
	}
	RegisterLayer(LayerID, ContainerStack);
}

UPanelWidget* UNeonPrimaryGameLayout::FindHighestPanelWidget()
{
	UWidget* CurRoot = GetRootWidget();
	do
	{
		UPanelWidget* PanelWidget = Cast<UPanelWidget>(CurRoot);
		if (!IsValid(PanelWidget)) return nullptr;
		if (PanelWidget->CanHaveMultipleChildren() && PanelWidget->IsA<UCanvasPanel>())
		{
			return PanelWidget;
		}
		else
		{
			CurRoot = PanelWidget->GetChildAt(0);
			if (!IsValid(CurRoot)) return nullptr;
		}
	} while (true);

}
