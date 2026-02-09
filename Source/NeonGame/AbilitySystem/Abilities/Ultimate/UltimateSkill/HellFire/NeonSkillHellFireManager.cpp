// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonSkillHellFireManager.h"

#include "AkGameplayStatics.h"

ANeonSkillHellFireManager::ANeonSkillHellFireManager()
{
	PrimaryActorTick.bCanEverTick = true;
	bAlwaysRelevant = true;
}

void ANeonSkillHellFireManager::BeginPlay()
{
	Super::BeginPlay();
	
}

void ANeonSkillHellFireManager::MulticastPlayHellFireLaunchAudioEvent_Implementation(const FVector& Location)
{
	// Play Launch AudioEvent
	UAkGameplayStatics::PostEventAtLocation(HellFireLaunchAudioEvent, Location, FRotator::ZeroRotator, this);
}
