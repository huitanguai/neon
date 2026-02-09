// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonCombatHudEP.h"
#include "Layout/Geometry.h"
#include "GameFramework/Actor.h"
#include "Base/Character/NeonCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Character/LyraCharacterMovementComponent.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "AbilitySystemComponent.h"
#include "Character/LyraCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetTextLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/ProgressBar.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "NativeGameplayTags.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Math/Color.h"
#include "CommonUILibrary.h"
#include "Tools/NeonLogSetting.h"
#include "UI/Combat/NeonCombatHUDLayout.h"


#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonCombatHudEP)


UNeonCombatHudEP::UNeonCombatHudEP(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{

}

void UNeonCombatHudEP::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

void UNeonCombatHudEP::NativeConstruct()
{
	Super::NativeConstruct();
	APlayerController* PC = Cast<APlayerController>(GetOwningPlayer());
	if (PC)
	{
		PC->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);
		OnPossessedPawnChanged(nullptr, PC->GetPawn());
	}
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(GetWorld());
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	check(GlobalSettings);
	MessageEventHandle = MessageSubsystem.RegisterListener(GlobalSettings->MessageTag_Hud_PlayEP, this, &ThisClass::OnNotifyPlayEPHud);
	if (!GetWorld()) return;
	FTimerHandle TimerHandle;
	GetWorld()->GetTimerManager().SetTimer(TimerHandle, this, &UNeonCombatHudEP::DelayUpdateEnergyVal, 3.f);
}


void UNeonCombatHudEP::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	//if (IsNotTick) return;
	if (!ProgressBar) return;
	if (EpRecord.IsEmpty())return;
	float DeltaValue = GetHealDeltaValue(InDeltaTime);
	float CurValue = ProgressBar->GetPercent();
	CurValue += DeltaValue;
	CurValue = FMath::Clamp(CurValue, 0.f, 1.f);
	ProgressBar->SetPercent(CurValue);
	ChangeHPColor(CurValue);
	/*
	float ctime = TotalTime + InDeltaTime;
	float InterpValue = FMath::FInterpTo(StartPercent, EndPercent, ctime, 10);
	ProgressBar->SetPercent(InterpValue);
	*/
}

void UNeonCombatHudEP::NativeDestruct()
{
	if (AnimError)
	{
		UnbindAllFromAnimationFinished(AnimError);
	}
	Super::NativeDestruct();

}

void UNeonCombatHudEP::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	if (IsValid(OldPawn))
	{
		ALyraCharacter* LC = Cast<ALyraCharacter>(OldPawn);
		if (!IsValid(LC)) return;
		ULyraHealthComponent* LHComp = LC->GetHealthComponent();
		if (IsValid(LHComp))
		{
			LHComp->OnEnergyChanged.RemoveDynamic(this, &UNeonCombatHudEP::HandleEnergyChanged);
			LHComp->OnEnergyCostFail.RemoveDynamic(this, &UNeonCombatHudEP::HandleEnergyCostFail);
		}
	}
	if (IsValid(NewPawn))
	{
		ALyraCharacter* LC = Cast<ALyraCharacter>(NewPawn);
		if (!IsValid(LC)) return;
		ULyraHealthComponent* LHComp = LC->GetHealthComponent();
		if (IsValid(LHComp))
		{
			LHComp->OnEnergyChanged.AddUniqueDynamic(this, &UNeonCombatHudEP::HandleEnergyChanged);
			HandleEnergyChanged(LHComp, LHComp->GetEnergyMax(), LHComp->GetEnergy(), nullptr);
			LHComp->OnEnergyCostFail.AddUniqueDynamic(this, &UNeonCombatHudEP::HandleEnergyCostFail);
		}
	}
}

void UNeonCombatHudEP::DelayUpdateEnergyVal()
{
	APlayerController* PC = Cast<APlayerController>(GetOwningPlayer());
	if (!IsValid(PC)) return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(PC->GetPawn());
	if (!IsValid(LC)) return;
	ULyraHealthComponent* LHComp = LC->GetHealthComponent();
	if (!IsValid(LHComp)) return;
	float EP_Max = LHComp->GetEnergyMax();
	float EP = LHComp->GetEnergy();
	HandleEnergyChanged(LHComp, EP_Max, EP, nullptr);
}

void UNeonCombatHudEP::HandleEnergyChanged(ULyraHealthComponent* HealthComponent, float OldValue, float NewValue, AActor* Instigator)
{
	float EP_Max = HealthComponent->GetEnergyMax();
	if (EP_Max <= 0.f)
	{
		return;
	}
	UWidget* FindParentWidget = UCommonUILibrary::FindParentWidgetOfType(this, UNeonCombatHUDLayout::StaticClass());
	UNeonCombatHUDLayout* FindParentCombatHUD = Cast<UNeonCombatHUDLayout>(FindParentWidget);
	if (nullptr != FindParentCombatHUD)
	{
		FindParentCombatHUD->SetIsShowCombat(true);
	}

	float p = NewValue / EP_Max;
	p = FMath::Clamp(p, 0.f, 1.f);
	if (ProgressBar) ProgressBar->SetPercent(p);
	ChangeHPColor(p);
	/*

	TotalTime = 0.f;
	StartPercent = OldValue / EP_Max;
	EndPercent = NewValue / EP_Max;
	if ((EndPercent < LowEnergyPercentRate) != IsLow)
	{
		IsLow = EndPercent < LowEnergyPercentRate;
		if (IsLow)
		{
			ProgressBar->SetFillColorAndOpacity(LowEPColor);
		}
		else
		{
			ProgressBar->SetFillColorAndOpacity(NormalEPColor);
		}
	}
	else
	{
		if (!FMath::IsNearlyZero(EndPercent, 0.00001))
		{
			IsNotTick = false;
			if (FMath::IsNearlyEqual(EndPercent, 1.f, 0.00001))
			{
				ProgressBar->SetPercent(1.f);
				IsNotTick = true;
			}
		}
		else
		{
			ProgressBar->SetPercent(EndPercent);
			IsNotTick = true;
		}
	}
	*/
}

void UNeonCombatHudEP::HandleEnergyCostFail(ULyraHealthComponent* HealthComponent, float CurrentEnergy, float RequiredEnergy, AActor* Instigator)
{
	if (!AnimError) {
		NEON_UE_LOG(this, LogLyra, Error, TEXT("AnimError is null!"));
		return;
	}
	UnbindAllFromAnimationFinished(AnimError);
	PlayAnimation(AnimError);
	FWidgetAnimationDynamicEvent FinishedEvent;
	FinishedEvent.BindDynamic(this, &UNeonCombatHudEP::OnAnimErrorFinished);
	BindToAnimationFinished(AnimError, FinishedEvent);
}

void UNeonCombatHudEP::OnAnimErrorFinished()
{
	if (!IsValid(this)) return;
	ReSetWidget();
	NEON_UE_LOG(this, LogLyra, Log, TEXT("AnimError finished."));
}

void UNeonCombatHudEP::OnNotifyPlayEPHud(FGameplayTag Channel, const FNeonPlayRecoveryHudMessage& Payload)
{
	if (!ProgressBar) return;

	if (Payload.IsPlay)
	{
		EpRecord.Add(Payload.Index, TTuple<float, float, float>(Payload.TagetValue, Payload.Speed, 0.f));
	}
	else
	{
		EpRecord.Remove(Payload.Index);
	}
}

inline float UNeonCombatHudEP::GetHealDeltaValue(float DeltaTime)
{
	TArray<uint32> RemoveLis;
	float result{ 0.f };
	for (auto& i : EpRecord)
	{
		if (i.Value.Get<2>() >= i.Value.Get<0>())
		{
			RemoveLis.Add(i.Key);
			continue;
		}
		float value = DeltaTime * i.Value.Get<1>();
		i.Value.Get<2>() += value;
		result += value;
	}

	for (auto i : RemoveLis)
	{
		EpRecord.Remove(i);
	}

	APlayerController* PC = Cast<APlayerController>(GetOwningPlayer());
	if (!IsValid(PC)) return 0.f;
	ALyraCharacter* LC = Cast<ALyraCharacter>(PC->GetPawn());
	if (!IsValid(LC)) return 0.f;
	ULyraHealthComponent* LHComp = LC->GetHealthComponent();
	if (!IsValid(LHComp)) return 0.f;
	result = result / LHComp->GetEnergyMax();
	return result;
}

void UNeonCombatHudEP::ChangeHPColor(float Percent)
{
	if (!ProgressBar) return;
	if (!IsLow && Percent <= LowEnergyPercentRate)
	{
		ProgressBar->SetFillColorAndOpacity(LowEPColor);
		IsLow = true;
	}

	if (IsLow && Percent > LowEnergyPercentRate)
	{
		ProgressBar->SetFillColorAndOpacity(NormalEPColor);
		IsLow = false;
	}
}

