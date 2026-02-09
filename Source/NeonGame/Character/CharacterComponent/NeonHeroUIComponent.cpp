// Fill out your copyright notice in the Description page of Project Settings.


#include "NeonHeroUIComponent.h"

#include "AI/Character/NeonAICharacter.h"
#include "Base/Hit/HitReactionComponent.h"
#include "Character/LyraCharacter.h"
#include "Character/LyraHealthComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "UI/Subsystem/LyraUIManagerSubsystem.h"
#include "UMGExtCore/UMGExtUserWidget.h"

UNeonHeroUIComponent::UNeonHeroUIComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNeonHeroUIComponent::BeginPlay()
{
	Super::BeginPlay();
	OwnerCharacter = Cast<ALyraCharacter>(GetOwner());

	if (OwnerCharacter)
	{
		if (auto HitReactionComponent = OwnerCharacter->FindComponentByClass<UHitReactionComponent>())
		{
			if (OwnerCharacter->IsLocallyControlled() || OwnerCharacter->GetNetMode() == NM_Standalone)
			{
				HitReactionComponent->OnDamageEventReceived.AddUniqueDynamic(this, &UNeonHeroUIComponent::OnDamageReceived);
			}
		}

		if (OwnerCharacter->IsLocallyControlled() || OwnerCharacter->GetNetMode() == NM_Standalone)
		{
			if (ULyraHealthComponent* HealthComp = OwnerCharacter->FindComponentByClass<ULyraHealthComponent>())
			{
				HealthComp->OnDeathStarted.AddUniqueDynamic(this, &UNeonHeroUIComponent::OnOwnerDeathStarted);
				HealthComp->OnDeathFinished.AddUniqueDynamic(this, &UNeonHeroUIComponent::OnOwnerDeathFinished);
			}
		}
	}
}

void UNeonHeroUIComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TimerHandle_HandleMissedHUDAnimation);
	}

	if (OwnerCharacter && (OwnerCharacter->IsLocallyControlled() || OwnerCharacter->GetNetMode() == NM_Standalone))
	{
		if (ULyraHealthComponent* HealthComp = OwnerCharacter->FindComponentByClass<ULyraHealthComponent>())
		{
			HealthComp->OnDeathStarted.RemoveDynamic(this, &UNeonHeroUIComponent::OnOwnerDeathStarted);
			HealthComp->OnDeathFinished.RemoveDynamic(this, &UNeonHeroUIComponent::OnOwnerDeathFinished);
		}

		if (ULyraUIManagerSubsystem* UIManagerSubsystem = ULyraUIManagerSubsystem::Get(this))
		{
			UIManagerSubsystem->HideWidget(HUDName, true);
			UIManagerSubsystem->HideWidget(HitFeedbackHUDName, true);
			UIManagerSubsystem->HideWidget(HitMissedHUDName, true);
		}
	}
}

void UNeonHeroUIComponent::OnDamageReceived(const FRepDamageInfo& DamageInfo)
{
	if (OwnerCharacter == nullptr)
		return;
	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (!GlobalSettings)
		return;
	if (DamageInfo.GetDamage() <= 0)
		return;

	FVector DamageOrigin = DamageInfo.GetDamageOrigin();
	// 如果伤害来源是AI角色，使用AI角色的位置作为伤害原点
	if (ANeonAICharacter* AICharacter = Cast<ANeonAICharacter>(DamageInfo.GetDamageCauser()))
	{
		DamageOrigin = AICharacter->GetActorLocation();
	}
	const FVector HitLocation = DamageInfo.GetHitLocation();

	FVector Direction = (DamageOrigin - HitLocation).GetSafeNormal2D();

	FRotator ControlRot = OwnerCharacter->GetControlRotation();
	ControlRot.Pitch = 0.f;
	ControlRot.Roll = 0.f;

	const FVector ControlForward = FRotationMatrix(ControlRot).GetUnitAxis(EAxis::X);
	const FVector ControlRight = FRotationMatrix(ControlRot).GetUnitAxis(EAxis::Y);

	const float ForwardDot = FVector::DotProduct(ControlForward, Direction);
	const float RightDot = FVector::DotProduct(ControlRight, Direction);
	const float BackwardDot = -ForwardDot;

	ULyraUIManagerSubsystem* UIManagerSubsystem = ULyraUIManagerSubsystem::Get(this);
	if (IsValid(UIManagerSubsystem))
	{
		UUserWidget* HUD = UIManagerSubsystem->ShowWidget(HUDName);
		if (IsValid(HUD))
		{
			int32 DirectionIndex = 3;
			if (ForwardDot > 0.5f)
			{
				DirectionIndex = 2; // 前方
			}
			else if (BackwardDot > 0.5f)
			{
				DirectionIndex = 3; // 后方
			}
			else if (RightDot > 0.5f)
			{
				DirectionIndex = 1; // 右侧
			}
			else if (RightDot < -0.5f)
			{
				DirectionIndex = 0; // 左侧
			}

			UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(this);
			FHUDPlayerBeHurtMessage Message{DirectionIndex};
			MessageSystem.BroadcastMessage(FGameplayTag::RequestGameplayTag(FName("MessageTag.HUD.PlayerBeHurt")), Message);
		}

		UUserWidget* FeedbackHUD = UIManagerSubsystem->ShowWidget(HitFeedbackHUDName);
		if (IsValid(FeedbackHUD))
		{
			if (DamageInfo.GetDamageTypeTag() == FGameplayTag::RequestGameplayTag("Damage.Falling"))
			{
				return;
			}

			AActor* Causer = DamageInfo.GetDamageCauser() == nullptr ? DamageInfo.GetDamageInstigator() : DamageInfo.GetDamageCauser();
			UGameplayMessageSubsystem& MessageSystem = UGameplayMessageSubsystem::Get(this);
			FHUDPlayerHitFeedbackMessage HitFeedbackMessage{Direction, Causer};
			MessageSystem.BroadcastMessage(GlobalSettings->Message_CameraPostProcess_PlayerBeHurt, HitFeedbackMessage);
		}
	}
}

void UNeonHeroUIComponent::HandleHitMissedHUD(const FVector2D& Direction)
{
	if (OwnerCharacter == nullptr)
	{
		return;
	}

	if (!(OwnerCharacter->IsLocallyControlled() || OwnerCharacter->GetNetMode() == NM_Standalone))
	{
		return;
	}

	UWorld* World = GetWorld();

	if (World == nullptr)
	{
		return;
	}

	ULyraUIManagerSubsystem* UIManagerSubsystem = ULyraUIManagerSubsystem::Get(this);
	if (IsValid(UIManagerSubsystem))
	{
		UUMGExtUserWidget* HUD = Cast<UUMGExtUserWidget>(UIManagerSubsystem->ShowWidget(HitMissedHUDName));
		if (IsValid(HUD))
		{
			const FName DirectionType = GetDirectionName(Direction);
			UWidgetAnimation* PlayAnimation = nullptr;
			if (DirectionType == TEXT("Up"))
			{
				PlayAnimation = HUD->GetAnimationByName(TEXT("AnimStartTop"));
			}
			else if (DirectionType == TEXT("Down"))
			{
				PlayAnimation = HUD->GetAnimationByName(TEXT("AnimStartBottom"));
			}
			else if (DirectionType == TEXT("Left"))
			{
				PlayAnimation = HUD->GetAnimationByName(TEXT("AnimStartLeft"));
			}
			else if (DirectionType == TEXT("Right"))
			{
				PlayAnimation = HUD->GetAnimationByName(TEXT("AnimStartRight"));
			}
			else
			{
				UIManagerSubsystem->HideWidget(HitMissedHUDName);
				return;
			}

			if (IsValid(PlayAnimation))
			{
				World->GetTimerManager().ClearTimer(TimerHandle_HandleMissedHUDAnimation);

				HUD->PlayAnimationForward(PlayAnimation);

				FTimerDelegate TimerDelegate;
				TimerDelegate.BindUObject(this, &UNeonHeroUIComponent::OnHiddenHitMissedHUD);
				World->GetTimerManager().SetTimer(TimerHandle_HandleMissedHUDAnimation, TimerDelegate, PlayAnimation->GetEndTime(), false);
			}

			// UKismetSystemLibrary::PrintString(this, FString::Printf(TEXT("MissedDirection %s"), *DirectionType.ToString()));
		}
	}
}


FName UNeonHeroUIComponent::GetDirectionName(const FVector2D& Direction)
{
	if (Direction.SizeSquared() < 0.1f)
	{
		return TEXT("Up"); // 上
	}

	// 计算角度（弧度转角度）
	float Angle = FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));

	// 标准化角度到0-360
	if (Angle < 0) Angle += 360;

	// 判断方向
	if (Angle >= 315 || Angle < 45)
	{
		return TEXT("Right"); // 右
	}
	else if (Angle >= 45 && Angle < 135)
	{
		return TEXT("Up"); // 上
	}
	else if (Angle >= 135 && Angle < 225)
	{
		return TEXT("Left"); // 左
	}
	else
	{
		return TEXT("Down"); // 下
	}
}

void UNeonHeroUIComponent::OnHiddenHitMissedHUD()
{
	ULyraUIManagerSubsystem* UIManagerSubsystem = ULyraUIManagerSubsystem::Get(this);

	if (IsValid(UIManagerSubsystem))
	{
		UIManagerSubsystem->HideWidget(HitMissedHUDName);
	}
}


void UNeonHeroUIComponent::OnOwnerDeathStarted(AActor* OwningActor)
{
	if (!(OwnerCharacter && (OwnerCharacter->IsLocallyControlled() || OwnerCharacter->GetNetMode() == NM_Standalone)))
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TimerHandle_HandleMissedHUDAnimation);
	}

	if (ULyraUIManagerSubsystem* UIManagerSubsystem = ULyraUIManagerSubsystem::Get(this))
	{
		UIManagerSubsystem->HideWidget(HUDName);
		UIManagerSubsystem->HideWidget(HitFeedbackHUDName);
		UIManagerSubsystem->HideWidget(HitMissedHUDName);
	}
}

void UNeonHeroUIComponent::OnOwnerDeathFinished(AActor* OwningActor)
{
	OnOwnerDeathStarted(OwningActor);
}
