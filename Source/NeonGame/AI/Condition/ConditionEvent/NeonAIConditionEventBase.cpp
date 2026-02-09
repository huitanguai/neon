// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAIConditionEventBase.h"
#include "BlueprintNodeHelpers.h"
#include "SceneView.h"
#include "AI/NeonAIBlueprintLibrary.h"
#include "AI/Character/NeonAICharacter.h"
#include "Engine/GameViewportClient.h"

UNeonAIConditionEventBase::UNeonAIConditionEventBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bHasK2_OnInitialize = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_OnInitialize"), *this, *StaticClass());
	bHasK2_OnDeinitialize = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_OnDeinitialize"), *this, *StaticClass());
	bHasK2_OnTick = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_OnTick"), *this, *StaticClass());
	bHasK2_OnTryHandleEventSucceed = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_OnTryHandleEventSucceed"), *this, *StaticClass());
	bHasK2_OnEventSucceed = BlueprintNodeHelpers::HasBlueprintFunction(TEXT("K2_OnEventSucceed"), *this, *StaticClass());
	bEnableTick = false;
	TickRate = 0.1f;
}

UWorld* UNeonAIConditionEventBase::GetWorld() const
{
	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		if (UObject* Outer = GetOuter())
		{
			return Outer->GetWorld();
		}
	}
	
	return nullptr;
}

UNeonAIConditionEventBase* UNeonAIConditionEventBase::CreateAIConditionEvent(
	AActor* InOwner,
	UNeonAIConditionEventBase* Template,
	const FOnNeonAIConditionEventSucceed& BindEventSucceed)
{
	if (!IsValid(InOwner))
	{
		return nullptr;
	}

	if (!IsValid(Template))
	{
		return nullptr;
	}

	UNeonAIConditionEventBase* ServiceBase = NewObject<UNeonAIConditionEventBase>(
		InOwner,
		Template->GetClass(),
		NAME_None,
		RF_NoFlags,
		Template);

	check(ServiceBase);
	
	ServiceBase->OnEventSucceed = BindEventSucceed;
	ServiceBase->Initialize(InOwner);
	return ServiceBase;
}

void UNeonAIConditionEventBase::RemoveAIConditionEvent(UNeonAIConditionEventBase* Instance)
{
	if (IsValid(Instance))
	{
		Instance->Deinitialize();
		Instance->MarkAsGarbage();
	}
}

void UNeonAIConditionEventBase::Initialize(AActor* InOwner)
{
	OwnerActor = InOwner;

	if (bHasK2_OnInitialize)
	{
		K2_OnInitialize(InOwner);
	}

	if (bEnableTick)
	{
		StartTick();
	}
}

void UNeonAIConditionEventBase::Deinitialize()
{
	if (bHasK2_OnDeinitialize)
	{
		K2_OnDeinitialize();		
	}

	EndTick();
}

void UNeonAIConditionEventBase::TryHandleEventSucceed()
{
	if (bHasK2_OnTryHandleEventSucceed)
	{
		K2_OnTryHandleEventSucceed();
	}
	
	if (UNeonAIBlueprintLibrary::CheckNeonAICondition(Cast<ANeonAICharacter>(OwnerActor), nullptr, Condition))
	{
		EventSucceed();
	}
}

void UNeonAIConditionEventBase::EventSucceed()
{
	if (bHasK2_OnEventSucceed)
	{
		K2_OnEventSucceed();
	}

	OnEventSucceed.ExecuteIfBound(FNeonAIConditionEventSucceedInfo(this));
}

void UNeonAIConditionEventBase::StartTick()
{
	if (GetWorld())
	{
		if (TickRate <= 0.f)
		{
			FTimerManagerTimerParameters TimerManagerTimerParameters;
			TimerManagerTimerParameters.bLoop = true;
			TimerManagerTimerParameters.bMaxOncePerFrame = true;
			TimerManagerTimerParameters.FirstDelay = -1.f;

			FTimerDelegate TimerDelegate;
			TimerDelegate.BindUObject(this, &UNeonAIConditionEventBase::ExecuteTick);
			GetWorld()->GetTimerManager().SetTimer(Tick_TimerHandle, TimerDelegate ,0.001f, TimerManagerTimerParameters);
		}
		else
		{
			FTimerDelegate TimerDelegate;
			TimerDelegate.BindUObject(this, &UNeonAIConditionEventBase::ExecuteTick);
			GetWorld()->GetTimerManager().SetTimer(Tick_TimerHandle, TimerDelegate ,TickRate, true);
		}
	}
}

void UNeonAIConditionEventBase::EndTick()
{
	if (Tick_TimerHandle.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(Tick_TimerHandle);
	}
}

void UNeonAIConditionEventBase::ExecuteTick()
{
	if (GetWorld())
	{
		float DeltaTime = GetWorld()->GetDeltaSeconds();
	
		if (TickRate > DeltaTime)
		{
			DeltaTime = TickRate;
		}
	
		Tick(DeltaTime);
	}
}

void UNeonAIConditionEventBase::Tick(float DeltaTime)
{
	if (bHasK2_OnTick)
	{
		K2_OnTick(DeltaTime);
	}
}
