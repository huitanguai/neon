// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Item/ItemInteract/NeonItemInteractBase.h"
#include "ItemInteractData.generated.h"



class ALyraCharacter;


UCLASS(Blueprintable)
class NEONGAME_API UItemInteractDataBase : public UObject
{
	GENERATED_BODY()

public:
	

	int32 InteractActionID{ -1 };
};


UCLASS(Blueprintable)
class NEONGAME_API UItemInteractData_Record : public UItemInteractDataBase
{
	GENERATED_BODY()

public:

	double LastInteractTime{ -DBL_MAX };
};