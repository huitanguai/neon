// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonAbilityLogicHelperControllerComponent.h"
#include "Net/UnrealNetwork.h"


UNeonAbilityLogicHelperControllerComponent::UNeonAbilityLogicHelperControllerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
	
	bAutoRegister = true;
	bAutoActivate = true;
	bWantsInitializeComponent = true;

	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.bCanEverTick = true;
}

void UNeonAbilityLogicHelperControllerComponent::BeginPlay()
{
	Super::BeginPlay();
	
}

void UNeonAbilityLogicHelperControllerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void UNeonAbilityLogicHelperControllerComponent::InitializeComponent()
{
	Super::InitializeComponent();

	if (APlayerController* PC = GetController<APlayerController>())
	{
		PC->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);
	}
}

void UNeonAbilityLogicHelperControllerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UNeonAbilityLogicHelperControllerComponent::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	K2_OnPossessedPawnChanged(OldPawn, NewPawn);
}
