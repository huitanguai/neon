// Copyright Epic Games, Inc. All Rights Reserved.

#include "NeonCombatHudHP.h"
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
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetTextLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/Slider.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "NativeGameplayTags.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "Math/Color.h"
#include "CommonUILibrary.h"
#include "UI/Combat/NeonCombatHUDLayout.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NeonCombatHudHP)


UNeonCombatHudHP::UNeonCombatHudHP(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{

}

void UNeonCombatHudHP::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

void UNeonCombatHudHP::NativeConstruct()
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
	MessageEventHandle = MessageSubsystem.RegisterListener(GlobalSettings->MessageTag_Hud_PlayHP, this, &ThisClass::OnNotifyPlayHPHud);
	if (!GetWorld()) return;
	FTimerHandle TimerHandle;
	GetWorld()->GetTimerManager().SetTimer(TimerHandle, this, &UNeonCombatHudHP::DelayUpdateHealthVal, 2.f);
}


void UNeonCombatHudHP::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	if (!HealRecord.IsEmpty())
	{
		float DeltaValue = GetHealDeltaValue(InDeltaTime);
		if (ProgressBarFill)
		{
			ProgressBarFill->SetPercent(ProgressBarFill->GetPercent() + DeltaValue);
			ChangeHPColor(ProgressBarFill->GetPercent());
			if (SliderBarFillIcon) SliderBarFillIcon->SetValue(ProgressBarFill->GetPercent());
		}
		
		return;
	}
	if (!ProgressBar) return;
	if (ProgressBar->GetPercent() <= ProgressBarFill->GetPercent()) return;
	ProgressBar->SetPercent(ProgressBar->GetPercent() - InDeltaTime * SmoothProgressSpeed);

	Super::NativeTick(MyGeometry, InDeltaTime);
}

void UNeonCombatHudHP::NativeDestruct()
{
	if (UWorld* CurWorld = GetWorld())
	{
		UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(CurWorld);
		MessageSubsystem.UnregisterListener(MessageEventHandle);
	}

	HealRecord.Empty();
	Super::NativeDestruct();
}

void UNeonCombatHudHP::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	if (IsValid(OldPawn))
	{
		ALyraCharacter* LC = Cast<ALyraCharacter>(OldPawn);
		if (!IsValid(LC)) return;
		ULyraHealthComponent* LHComp = LC->GetHealthComponent();
		if (IsValid(LHComp))
		{
			LHComp->OnHealthChanged.RemoveDynamic(this, &UNeonCombatHudHP::HandleHealthChanged);
		}
	}
	if (IsValid(NewPawn))
	{
		ALyraCharacter* LC = Cast<ALyraCharacter>(NewPawn);
		if (!IsValid(LC)) return;
		ULyraHealthComponent* LHComp = LC->GetHealthComponent();
		if (IsValid(LHComp))
		{
			LHComp->OnHealthChanged.AddUniqueDynamic(this, &UNeonCombatHudHP::HandleHealthChanged);
			HandleHealthChanged(LHComp, LHComp->GetMaxHealth(), LHComp->GetHealth(), nullptr);
		}
	}
}

void UNeonCombatHudHP::DelayUpdateHealthVal()
{
	APlayerController* PC = Cast<APlayerController>(GetOwningPlayer());
	if (!IsValid(PC)) return;
	ALyraCharacter* LC = Cast<ALyraCharacter>(PC->GetPawn());
	if (!IsValid(LC)) return;
	ULyraHealthComponent* LHComp = LC->GetHealthComponent();
	if (!IsValid(LHComp)) return;
	float HP_Max = LHComp->GetMaxHealth();
	HandleHealthChanged(LHComp, HP_Max, HP_Max, nullptr);
}

void UNeonCombatHudHP::HandleHealthChanged(ULyraHealthComponent* HealthComponent, float OldValue, float NewValue, AActor* Instigator)
{
	UWidget* FindParentWidget = UCommonUILibrary::FindParentWidgetOfType(this, UNeonCombatHUDLayout::StaticClass());
	UNeonCombatHUDLayout* FindParentCombatHUD = Cast<UNeonCombatHUDLayout>(FindParentWidget);
	if (nullptr != FindParentCombatHUD)
	{
		FindParentCombatHUD->SetIsShowCombat(true);
	}
	float MaxHeal = HealthComponent->GetMaxHealth();
	if (MaxHeal <= 0) return;
	float p = NewValue / MaxHeal;
	if (ProgressBarFill) ProgressBarFill->SetPercent(p);
	if (SliderBarFillIcon) SliderBarFillIcon->SetValue(p);
	ChangeHPColor(p);
}

void UNeonCombatHudHP::OnNotifyPlayHPHud(FGameplayTag Channel, const FNeonPlayRecoveryHudMessage& Payload)
{
	if (!ProgressBar || !ProgressBarFill) return;
	
	if (Payload.IsPlay)
	{
		ProgressBar->SetPercent(ProgressBarFill->GetPercent());
		HealRecord.Add(Payload.Index, TTuple<float, float, float>(Payload.TagetValue, Payload.Speed, 0.f));
	}
	else
	{
		HealRecord.Remove(Payload.TagetValue);
	}
	
}

inline float UNeonCombatHudHP::GetHealDeltaValue(float DeltaTime)
{
	TArray<uint32> RemoveLis;
	float result{ 0.f };
	for (auto &i : HealRecord)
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
		HealRecord.Remove(i);
	}

	APlayerController* PC = Cast<APlayerController>(GetOwningPlayer());
	if (!IsValid(PC)) return 0.f;
	ALyraCharacter* LC = Cast<ALyraCharacter>(PC->GetPawn());
	if (!IsValid(LC)) return 0.f;
	ULyraHealthComponent* LHComp = LC->GetHealthComponent();
	if (!IsValid(LHComp)) return 0.f;
	result = result / LHComp->GetMaxHealth();
	return result;
}

void UNeonCombatHudHP::ChangeHPColor(float Percent)
{
	if (!ProgressBarFill) return;
	if (!IsLow && Percent <= LowHPPercentRate)
	{
		NormalHPColor = ProgressBarFill->GetFillColorAndOpacity();
		ProgressBarFill->SetFillColorAndOpacity(LowHPColor);
		IsLow = true;
	}

	if (IsLow && Percent > LowHPPercentRate)
	{
		ProgressBarFill->SetFillColorAndOpacity(NormalHPColor);
		IsLow = false;
	}
}
