// Fill out your copyright notice in the Description page of Project Settings.


#include "DrawDebugHelpers.h"
#include "AI/NeonAILog.h"
#include "NeonAIMusicBoxActor.h"

ANeonAIMusicBoxActor::ANeonAIMusicBoxActor() : Super()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}

ANeonAIMusicSphereActor::ANeonAIMusicSphereActor() : Super()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}

ANeonAIMusicCapsuleActor::ANeonAIMusicCapsuleActor()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}
