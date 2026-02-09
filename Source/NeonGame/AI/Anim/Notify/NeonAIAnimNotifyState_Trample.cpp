// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIAnimNotifyState_Trample.h"

#include "Base/Components/NeonTrampleTraceComponent.h"
#include "GameFramework/Actor.h"


UNeonTrampleTraceComponent* UNeonAIAnimNotifyState_Trample::FindComponentByClass_AS(AActor* Actor)
{
	if (Actor)
	{
		return Actor->FindComponentByClass<UNeonTrampleTraceComponent>();	
	}
	else
	{
		return nullptr;
	}
	
}
