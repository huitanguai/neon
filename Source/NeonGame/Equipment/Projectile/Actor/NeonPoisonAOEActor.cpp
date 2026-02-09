// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonPoisonAOEActor.h"

#include "DrawDebugHelpers.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Buff/NeonBuffManagerSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"


ANeonPoisonAOEActor::ANeonPoisonAOEActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ANeonPoisonAOEActor::InitAOE(const FNeonAOEInitParamsBase& InitParams)
{
	Super::InitAOE(InitParams);
	// Uses class defaults/DataAsset for BuffConfigs/Cough data; no extra params expected from fragment.
}

void ANeonPoisonAOEActor::ApplyAOEEffect()
{
	TArray<AActor*> Overlaps;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjTypes;
	ObjTypes.Add(UEngineTypes::ConvertToObjectType(ECollisionChannel::ECC_Pawn));

	// 扫描范围
	UKismetSystemLibrary::SphereOverlapActors(
		GetWorld(),
		GetActorLocation(),
		Radius,
		ObjTypes,
		APawn::StaticClass(),
		{},
		Overlaps
	);
	
#if WITH_EDITOR
	if (bShowDebug)
	{
		DrawDebugSphere(GetWorld(), GetActorLocation(), Radius, 12, FColor::Red, false, TickInterval);
	}
#endif
	
	if (UNeonBuffManagerSubsystem* BuffManager = UNeonBuffManagerSubsystem::Get(this))
	{
		for (AActor* Target : Overlaps)
		{
			if (!Target) continue;
			
			for (auto& BuffConfig : BuffConfigs)
			{
				if (BuffConfig.BuffType == ENeonBuffType::Poison)
				{
					FBuffContext BuffContext;
					BuffManager->AddBuff(Target, BuffConfig, BuffContext, GetOwner());
					continue;
				}
				
				FBuffContext BuffContext;
				BuffManager->AddBuff(Target, BuffConfig, BuffContext, GetOwner());
			}
		}
	}
}
