// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonWepaonContinuKillTips.h"

#include "AkGameplayStatics.h"
#include "Components/CanvasPanel.h"
#include "GameFramework/Pawn.h"

void UNeonWepaonContinuKillTips::SetKillText_Implementation(int32 KillCount)
{
	if (KillCount > 0 && IsValid(NmbText))
	{
		if (IsValid(MainPanel))
		{
			MainPanel -> SetRenderOpacity(1.f);
		}
		NmbText->SetText(FText::FromString(FString::Printf(TEXT("%d"), KillCount)));
		PlaySetTextAnimation();
	}
}

void UNeonWepaonContinuKillTips::PlayShowAnimation_Implementation()
{
	if (Animationkill.Get())
	{
		PlayAnimation(Animationkill);
	}
	
	if (ContinueKillShowAudio.Get())
	{
		if (APawn* Pawn = GetOwningPlayerPawn())
		{
			UAkGameplayStatics::PostEvent(ContinueKillShowAudio,Pawn,0,FOnAkPostEventCallback());
		}
	}
	
	if (IsValid(MainPanel))
	{
		MainPanel -> SetRenderOpacity(1.f);
	}
}

void UNeonWepaonContinuKillTips::PlaySetTextAnimation_Implementation()
{
	if (Animationreaction.Get() && !IsAnimationPlaying(Animationreaction))
	{
		PlayAnimation(Animationreaction);
	}
}

bool UNeonWepaonContinuKillTips::PlayDisappearAnimation_Implementation()
{
	if (Animationdisappear.Get())
	{
		PlayAnimation(Animationdisappear);
		return true;
	}
	return false;
}

void UNeonWepaonContinuKillTips::CheckStopAnimationWhenShow_Implementation()
{
	if (Animationdisappear.Get() && IsAnimationPlaying(Animationdisappear))
	{
		StopAnimation(Animationdisappear);
		PlayShowAnimation();
	}
}
