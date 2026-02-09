// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonCam_Ragdoll.h"

#include "Character/LyraCharacter.h"
#include "Components/SkeletalMeshComponent.h"

// Abandoned
FVector UNeonCam_Ragdoll::GetFootWorldLocation()
{
	if (Hero.Get())
	{
		if (Hero->GetMesh())
		{
			return Hero->GetMesh()->GetSocketLocation(FName("Pelvis"));
		}
	}
	return Hero->GetActorLocation();
}
