// Fill out your copyright notice in the Description page of Project Settings.


#include "UNeonEmptyHandInstance.h"

#include "Base/Character/NeonCharacterBase.h"

void UUNeonEmptyHandInstance::OnEquipped()
{
	Super::OnEquipped();
	ANeonCharacterBase* Owner = Cast<ANeonCharacterBase>(GetPawn());
	if (!Owner) return;
	Owner -> GetNeonCharacterState().SetState(ENeonCharacterState::EmptyHand,true);
}

void UUNeonEmptyHandInstance::OnUnequipped()
{
	ANeonCharacterBase* Owner = Cast<ANeonCharacterBase>(GetPawn());
	if (!Owner) return;
	Owner -> GetNeonCharacterState().SetState(ENeonCharacterState::EmptyHand,false);
	Super::OnUnequipped();
}
