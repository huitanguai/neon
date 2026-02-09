// Copyright 2025-2026 LuoYiyan . All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWeakWidget.h"
#include "Blueprint/UserWidget.h"
#include "SMontageInterruptCompoundWidget.h"
#include "GameFramework/HUD.h"
#include "MontageInterruptHUD.generated.h"

class SMontageInterruptCompoundWidget;
/**
 * 
 */
UCLASS()
class NEONGAME_API AMontageInterruptHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;

	void ShowMySlate();
	void RemoveMySlate();
 
private:
	TSharedPtr<SWeakWidget> WidgetContainer;
	// // 只在cpp里声明Slate Widget指针
	// static TSharedPtr<SMontageInterruptCompoundWidget> MontageInterruptCompoundWidget;
	UClass* MyClass;
	UUserWidget* MyUserWidget;
	
};
