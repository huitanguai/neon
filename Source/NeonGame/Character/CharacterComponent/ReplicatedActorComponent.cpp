// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/CharacterComponent/ReplicatedActorComponent.h"


UReplicatedActorComponent::UReplicatedActorComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}


void UReplicatedActorComponent::BeginPlay()
{
	Super::BeginPlay();
}


void UReplicatedActorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

