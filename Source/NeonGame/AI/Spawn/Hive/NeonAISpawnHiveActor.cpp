// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/ArrowComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BillboardComponent.h"
#include "DrawDebugHelpers.h"
#include "NeonAISpawnHiveActor.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

// Sets default values
ANeonAISpawnHiveActor::ANeonAISpawnHiveActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	PrimitiveComponent = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultsRootSceneComponent"));
	RootComponent = PrimitiveComponent;
	if (RootComponent)
	{
		RootComponent->SetMobility(EComponentMobility::Movable);
	}

#if WITH_EDITORONLY_DATA
	ArrowComponent = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (ArrowComponent)
	{
		ArrowComponent->SetupAttachment(RootComponent);
	}
#endif // WITH_EDITORONLY_DATA
}

#if WITH_EDITORONLY_DATA
UArrowComponent* ANeonAISpawnHiveActor::GetArrowComponent() const { return ArrowComponent; }
#endif

bool ANeonAISpawnHiveActor::IsActive_Implementation() const
{
	return false;
}

void ANeonAISpawnHiveActor::SetActive_Implementation(bool bActive)
{
}

FNeonDamageResult ANeonAISpawnHiveActor::ReceiveDamage(const FNeonDamageContext& DamageContext)
{
	FNeonDamageResult Result = K2_OnReceiveDamage(DamageContext);
	return Result;
}

FNeonDamageResult ANeonAISpawnHiveActor::K2_OnReceiveDamage_Implementation(const FNeonDamageContext& DamageContext)
{
	return FNeonDamageResult();
}
