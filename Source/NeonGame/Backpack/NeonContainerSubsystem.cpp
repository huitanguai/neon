// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonContainerSubsystem.h"

#include "TimerManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Item/Item.h"


void UNeonContainerSubsystem::SortItemList(UItemContainer* ItemContainer)
{
	if (!ItemContainer) return;
	if (ItemContainer->ItemList.Num() <= 1)
	{
		return;
	}

	
	Algo::Sort(ItemContainer->ItemList, [](UItem* A, UItem* B)
		{
			return A->GetItemPos() < B->GetItemPos();
		});
}

