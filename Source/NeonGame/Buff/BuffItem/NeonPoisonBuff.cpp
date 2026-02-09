// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonPoisonBuff.h"

#include "TimerManager.h"
#include "AkAudioEvent.h"
#include "AkGameplayStatics.h"
#include "Character/LyraCharacter.h"
#include "PostProcess/CameraPostProcess/NeonCameraPostProcessMgrComponent.h"
#include "Engine/World.h"

void UNeonPoisonBuff::OnBuffApplied(FBuffContext* Context)
{
	Super::OnBuffApplied(Context);
	
	if (UWorld* World = GetWorld() )
	{
		if (CanCough())
		{
			if (!CoughTimerHandle.IsValid())
			{
				UE_LOG(LogTemp, Log, TEXT("%hs CoughTimerHandle"), __FUNCTION__);
				float CoughInterval = GetCoughTime();
				World->GetTimerManager().SetTimer(CoughTimerHandle, this, &UNeonPoisonBuff::PlayCough, CoughInterval, true, 0.1f);
			}
		}
	}
}

void UNeonPoisonBuff::OnBuffRemoved(FBuffContext* Context)
{
	ClearHandle();
	Super::OnBuffRemoved(Context);
}

void UNeonPoisonBuff::BeginDestroy()
{
	CoughTickTime = 1.f;
	CoughSound.Reset();
	Super::BeginDestroy();
}

bool UNeonPoisonBuff::CanCough() const
{
	AActor* Target = Owner.Get();
	if (IsValid(Target) && Target->IsA(ALyraCharacter::StaticClass()))
	{
		ENetMode NetMode = Target->GetNetMode();
		UE_LOG(LogTemp, Log, TEXT("%hs Owner: %s GetNetMode: %d"), __FUNCTION__, *Target->GetName(), NetMode);
		if (NetMode == NM_Client || NetMode == NM_Standalone)
		{
			return true;
		}
	}

	return false;
}

bool UNeonPoisonBuff::CanPlayPoisonScreenEffect() const
{
	AActor* Target = Owner.Get();
	if (IsValid(Target) && Target->IsA(ALyraCharacter::StaticClass()))
	{
		ALyraCharacter* Character = Cast<ALyraCharacter>(Target);
		if (Character && Character->IsLocallyControlled())
		{
			ENetMode NetMode = Target->GetNetMode();
			if (NetMode == NM_Client || NetMode == NM_Standalone)
			{
				return true;
			}
		}
	}
	return false;
}

void UNeonPoisonBuff::PlayCough()
{
	UE_LOG(LogTemp, Log, TEXT("%hs PlayCough"), __FUNCTION__);
	AActor* PlayerPawn = Owner.Get();
	if (IsValid(PlayerPawn) && PlayerPawn->IsA(ALyraCharacter::StaticClass()))
	{
		if (!CoughSound.IsNull())
		{
			UAkGameplayStatics::PostEvent(CoughSound.LoadSynchronous(),PlayerPawn,0,FOnAkPostEventCallback(),true);
		}
	}
}

void UNeonPoisonBuff::ClearHandle()
{
	if (UWorld* World = GetWorld())
	{
		if (CoughTimerHandle.IsValid())
		{
			World->GetTimerManager().ClearTimer(CoughTimerHandle);
		}
	}
}

float UNeonPoisonBuff::GetCoughTime() const
{
	return CoughTickTime;
}
