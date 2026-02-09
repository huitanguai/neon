// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonItemWheelHud.h"
#include "Layout/Geometry.h"
#include "GameFramework/Actor.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "AbilitySystemComponent.h"
#include "Character/LyraCharacter.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "EnhancedInputSubsystems.h"
#include "Player/LyraLocalPlayer.h"
#include "Input/LyraInputComponent.h"
#include "Item/NeonBackpackComponent.h"
#include "Item/ItemData.h"
#include "Inventory/LyraInventoryItemInstance.h"
#include "DataRegistrySubsystem.h"
#include "Tools/NeonBlueprintFunctionLibrary.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonItemWheelHud)


UNeonItemWheelHud::UNeonItemWheelHud(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{

}

void UNeonItemWheelHud::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

void UNeonItemWheelHud::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Visible);

}


void UNeonItemWheelHud::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	
}

void UNeonItemWheelHud::NativeDestruct()
{
	Super::NativeDestruct();
}

void UNeonItemWheelHud::OpenWheelHud()
{
	APlayerController* PC = Cast<APlayerController>(GetOwningPlayer());
	check(PC);
	const ULyraLocalPlayer* LP = Cast<ULyraLocalPlayer>(PC->GetLocalPlayer());
	check(LP);
	UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	check(Subsystem);
	Subsystem->AddMappingContext(WheelHudIMappingContext, InputMapPriority);
	ALyraCharacter* LC = Cast<ALyraCharacter>(PC->GetPawn());
	ULyraInputComponent* IC = Cast<ULyraInputComponent>(LC->InputComponent);
	ActionBindHandles.Add(IC->BindAction(MouseAction, ETriggerEvent::Triggered, this, &ThisClass::OnMouseInput).GetHandle());
	ActionBindHandles.Add(IC->BindAction(StickAction, ETriggerEvent::Triggered, this, &ThisClass::OnStickInput).GetHandle());
	ShowSelectItemName();

}

void UNeonItemWheelHud::CloseWheelHud()
{
	APlayerController* PC = Cast<APlayerController>(GetOwningPlayer());
	check(PC);
	const ULyraLocalPlayer* LP = Cast<ULyraLocalPlayer>(PC->GetLocalPlayer());
	check(LP);
	UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	check(Subsystem);
	Subsystem->RemoveMappingContext(WheelHudIMappingContext);
	ALyraCharacter* LC = Cast<ALyraCharacter>(PC->GetPawn());
	check(LC);
	ULyraInputComponent* IC = Cast<ULyraInputComponent>(LC->InputComponent);
	for (auto i : ActionBindHandles)
	{
		IC->RemoveBindingByHandle(i);
	}
	ActionBindHandles.Empty();

	UNeonBackpackComponent* BackpackC = LC->GetBackpackComponent();
	check(BackpackC);
	//BackpackC->RequestEquipmentWheelSlot(CurIndex);
}

void UNeonItemWheelHud::OnMouseInput(const FInputActionValue& ActionValue)
{
	if (ActionValue.Get<FVector2D>().X < MouseMinTriggerValue && ActionValue.Get<FVector2D>().Y < MouseMinTriggerValue) return;
	RotationWheelSelect(ActionValue);
}

void UNeonItemWheelHud::OnStickInput(const FInputActionValue& ActionValue)
{
	if (ActionValue.Get<FVector2D>().X < StickMinTriggerValue && ActionValue.Get<FVector2D>().Y < StickMinTriggerValue) return;
	RotationWheelSelect(ActionValue);
}

void UNeonItemWheelHud::RotationWheelSelect(const FInputActionValue& ActionValue)
{
	FVector2D CurActionValue = ActionValue.Get<FVector2D>();
	CurActionValue.Normalize();
	FVector2D StartDir{ 0, 1 };
	float DP = StartDir | CurActionValue;
	float CP = CurActionValue ^ StartDir;
	float R = FMath::Acos(DP);

	if (CP < 0)
	{
		R = -R + 2 * PI;
	}

	float Average = 2 * PI / WheelItemAmount;
	int32 Index = int32(R / Average);
	APlayerController* PC = Cast<APlayerController>(GetOwningPlayer());
	check(PC);
	ALyraCharacter* LC = Cast<ALyraCharacter>(PC->GetPawn());
	check(LC);
	//UNeonBackpackComponent* BackpackC = LC->GetBackpackComponent();
	//if(!BackpackC || !BackpackC->IsUnlockSlotIndex(Index)) return;
	CurIndex = Index;
	if (FrameRingSelect) FrameRingSelect->SetRenderTransformAngle(CurIndex * 360.f/ WheelItemAmount);
	//ShowSelectItemName();


	//if (CurActionValue.SizeSquared() <MouseThreshold * MouseThreshold) return;
	//CurActionValue.Normalize();
	//float Average = 2 * PI / WheelItemAmount;
	//float R = CurIndex * Average;
	///*右乘矩阵,逆时针
	//|0  -1|
	//|1   0|
	//*/
	//FVector2D CurVector{ FMath::Sin(PI * 0.5 + R), -FMath::Cos(PI * 0.5 + R) };
	//FVector2D RCurVector{ CurVector.Y, CurVector.X };
	//float DP = RCurVector | CurActionValue;
	//float CP = CurActionValue ^ RCurVector;
	//GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Green,
	//	FString::Printf(TEXT("Average %f, DP: %f  , FMath::Acos(DP) : %f , CP : %f , CurIndex : %d, CurIndex-WheelItemAmount  : %d"), Average, DP,  FMath::Acos(DP), CP, CurIndex, (CurIndex + WheelItemAmount) % WheelItemAmount));
	//if (FMath::Acos(DP) < Average * 0.5) return;
	//if (CP * DP > 0)
	//{
	//	++CurIndex;
	//}
	//else
	//{
	//	--CurIndex;
	//}
	//
	//CurIndex = (CurIndex + WheelItemAmount)% WheelItemAmount;
	//if (FrameRingSelect) FrameRingSelect->SetRenderTransformAngle(CurIndex * 60);
	
}

void UNeonItemWheelHud::ShowSelectItemName()
{
	APlayerController* PC = Cast<APlayerController>(GetOwningPlayer());
	check(PC);
	ALyraCharacter* LC = Cast<ALyraCharacter>(PC->GetPawn());
	check(LC);
	UNeonBackpackComponent* BackpackC = LC->GetBackpackComponent();
	check(BackpackC);
	/*
	ULyraInventoryItemInstance* ItemInstance = BackpackC->GetWheeSlotItem(CurIndex);
	if (nullptr == ItemInstance)
	{
		if (SelectItemName) SelectItemName->SetText(FText());
		return;
	}
	int32 ItemID = ItemInstance->GetItemID();
	const FItemData* ItemData = UNeonBlueprintFunctionLibrary::GetFItemDataByItemID(ItemID);
	if (nullptr == ItemData) return;

	if (SelectItemName) SelectItemName->SetText(FText::FromString(ItemData->Name));
	*/
}

