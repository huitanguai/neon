// Copyright Epic Games, Inc. All Rights Reserved.

#include "InjuriedFeedbackHUD.h"
#include "Layout/Geometry.h"
#include "GameFramework/Actor.h"
#include "Engine/Engine.h"
#include "AbilitySystemComponent.h"
#include "Animation/WidgetAnimation.h"
#include "Character/LyraCharacter.h"
#include "PostProcess/CameraPostProcess/NeonCameraPostProcessMgrComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Character/CharacterComponent/NeonHeroUIComponent.h"
#include "Tools/NeonGameplayGlobalGameSetting.h"
#include "UI/Combat/InjuriedFeedbackItemHUD.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(InjuriedFeedbackHUD)


UInjuriedFeedbackHUD::UInjuriedFeedbackHUD(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{

}

void UInjuriedFeedbackHUD::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

void UInjuriedFeedbackHUD::NativeConstruct()
{
	Super::NativeConstruct();
	InitializeFeedbackWidgets();

	const UNeonGameplayGlobalGameSetting* GlobalSettings = GetDefault<UNeonGameplayGlobalGameSetting>();
	if (!IsValid(GlobalSettings)) return;

	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageListenerHandle = MessageSubsystem.RegisterListener(GlobalSettings->Message_CameraPostProcess_PlayerBeHurt, this, &ThisClass::CameraPostProcessPlayerBeHurt);

	// 预填充槽位3个
	FeedbackSlots.SetNum(3);

	APlayerController* PC = GetOwningPlayer();
	if (!IsValid(PC)) return;
	PC->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::OnPossessedPawnChanged);
}

void UInjuriedFeedbackHUD::InitializeFeedbackWidgets()
{
	FeedbackWidgets.Empty();
	FeedbackWidgets.Add(WBPFeedback_0);
	FeedbackWidgets.Add(WBPFeedback_1);
	FeedbackWidgets.Add(WBPFeedback_2);
}

void UInjuriedFeedbackHUD::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpdateFeedbacks(InDeltaTime);
	RefreshUI();
}

void UInjuriedFeedbackHUD::NativeDestruct()
{
	Super::NativeDestruct();
	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
	MessageSubsystem.UnregisterListener(MessageListenerHandle);
}

void UInjuriedFeedbackHUD::CameraPostProcessPlayerBeHurt(FGameplayTag Channel, const FHUDPlayerHitFeedbackMessage& Payload)
{
	if (!IsValid(GetOwningPlayer()))
		return;

	AActor* Causer = Payload.DamageCauser.Get();
	if (!Causer)
		return;
	
	AddOrUpdateFeedback(Causer, Payload.HitLocationToCauser);
}

float UInjuriedFeedbackHUD::CalculateDamageIndicatorAngle(const FVector& Direction, const FRotator& CameraRotation) const
{
	FVector2D Direction2D(Direction.X, Direction.Y);
	Direction2D.Normalize();

	float CameraYawRad = FMath::DegreesToRadians(CameraRotation.Yaw);
	FVector2D CameraForward(FMath::Cos(CameraYawRad), FMath::Sin(CameraYawRad));

	float Dot = FVector2D::DotProduct(CameraForward, Direction2D);
	float Det = CameraForward.X * Direction2D.Y - CameraForward.Y * Direction2D.X;
	float AngleRad = FMath::Atan2(Det, Dot);
	return FMath::RadiansToDegrees(AngleRad);
}

void UInjuriedFeedbackHUD::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	for (int32 i = 0; i < FeedbackSlots.Num(); ++i)
	{
		FeedbackSlots[i].DamageCauser = nullptr;
	}
}

void UInjuriedFeedbackHUD::AddOrUpdateFeedback(AActor* DamageCauser, const FVector& HitDirection)
{
	int32 Index = INDEX_NONE;
	for (int32 i = 0; i < FeedbackSlots.Num(); ++i)
	{
		if (FeedbackSlots[i].DamageCauser == DamageCauser)
		{
			Index = i;
			break;
		}
	}

	if (Index != INDEX_NONE)
	{
		FInjuriedFeedbackData& FeedbackSlot = FeedbackSlots[Index];
		FeedbackSlot.HitDirection = HitDirection;
		FeedbackSlot.ElapsedTime = 0.f;
		FeedbackSlot.AnimStage = EFeedbackAnimStage::Start;
	}
	else
	{
		int32 EmptyIndex = INDEX_NONE;
		for (int32 i = 0; i < FeedbackSlots.Num(); ++i)
		{
			if (FeedbackSlots[i].DamageCauser == nullptr)
			{
				EmptyIndex = i;
				break;
			}
		}

		if (EmptyIndex == INDEX_NONE)
		{
			float MinRemain = TNumericLimits<float>::Max();
			int32 RemainIndex = 0;
			for (int32 i = 0; i < FeedbackSlots.Num(); ++i)
			{
				float CurrStageDuration = GetAnimStageDuration(FeedbackSlots[i].AnimStage);
				float CurrRemain = FMath::Max(CurrStageDuration - FeedbackSlots[i].ElapsedTime, 0.f);
				float Remain = CurrRemain;
				if (FeedbackSlots[i].AnimStage == EFeedbackAnimStage::Start)
				{
					Remain += GetAnimStageDuration(EFeedbackAnimStage::Out);
				}
				if (Remain < MinRemain)
				{
					MinRemain = Remain;
					RemainIndex = i;
				}
			}
			EmptyIndex = RemainIndex;
		}

		FInjuriedFeedbackData& FeedbackSlot = FeedbackSlots[EmptyIndex];
		FeedbackSlot.DamageCauser = DamageCauser;
		FeedbackSlot.HitDirection = HitDirection;
		FeedbackSlot.ElapsedTime = 0.f;
		FeedbackSlot.AnimStage = EFeedbackAnimStage::Start;
	}
}

float UInjuriedFeedbackHUD::GetAnimStageDuration(EFeedbackAnimStage Stage) const
{
	if (FeedbackWidgets.Num() == 0)
	{
		return 0.f;
	}

	UInjuriedFeedbackItemHUD* Widget = FeedbackWidgets[0];
	if (!Widget)
	{
		return 0.f;
	}

	// 读取动画长度的lambda，默认0.0f如果动画不存在
	auto GetAnimLength = [](UWidgetAnimation* Anim) -> float
	{
		return Anim ? (Anim->GetEndTime() - Anim->GetStartTime()) : 0.f;
	};

	const float StartDuration = GetAnimLength(Widget->AnimStart);
	const float OutDuration   = GetAnimLength(Widget->AnimOut);

	switch (Stage)
	{
	case EFeedbackAnimStage::Start:
		return StartDuration;
	case EFeedbackAnimStage::Out:
		return OutDuration;
	default:
		return 0.f;
	}
}

void UInjuriedFeedbackHUD::UpdateFeedbacks(float DeltaTime)
{
	for (int32 i = 0; i < FeedbackSlots.Num(); ++i)
	{
		FInjuriedFeedbackData& FeedbackSlot = FeedbackSlots[i];
		if (FeedbackSlots[i].DamageCauser == nullptr)
			continue;

		FeedbackSlot.ElapsedTime += DeltaTime;

		float CurrStageDuration = GetAnimStageDuration(FeedbackSlot.AnimStage);
		if (FeedbackSlot.ElapsedTime >= CurrStageDuration)
		{
			FeedbackSlot.ElapsedTime -= CurrStageDuration;
			switch (FeedbackSlot.AnimStage)
			{
			case EFeedbackAnimStage::Start:
				FeedbackSlot.AnimStage = EFeedbackAnimStage::Out;
				break;
			case EFeedbackAnimStage::Out:
				FeedbackSlot.DamageCauser = nullptr; // 结束，清槽
				FeedbackSlot.AnimStage = EFeedbackAnimStage::None;
				break;
			default:
				break;
			}
		}
	}
}

void UInjuriedFeedbackHUD::RefreshUI()
{
	for (int32 i = 0; i < FeedbackWidgets.Num(); ++i)
	{
		UInjuriedFeedbackItemHUD* Widget = FeedbackWidgets[i];
		if (!Widget)
			continue;

		FInjuriedFeedbackData& FeedbackSlot = FeedbackSlots[i];
		
		if (FeedbackSlots[i].DamageCauser == nullptr)
		{
			Widget->SetVisibility(ESlateVisibility::Hidden);
			FeedbackSlot.CurrentPlayingStage = EFeedbackAnimStage::None; // 重置
			continue;
		}

		APlayerController* PC = GetOwningPlayer();
		if (!IsValid(PC)) return;
		FRotator ControlRot = PC->GetControlRotation();
		ControlRot.Pitch = 0.f;
		ControlRot.Roll = 0.f;

		Widget->SetVisibility(ESlateVisibility::Visible);

		// 设置旋转
		FWidgetTransform Transform = Widget->GetRenderTransform();
		float Angle = CalculateDamageIndicatorAngle(FeedbackSlot.HitDirection, ControlRot);
		Transform.Angle = Angle;
		Widget->SetRenderTransform(Transform);

		// 只有阶段变化时才播放动画
		if (FeedbackSlot.AnimStage != FeedbackSlot.CurrentPlayingStage)
		{
			FeedbackSlot.CurrentPlayingStage = FeedbackSlot.AnimStage;

				// 播放对应动画
				switch (FeedbackSlot.AnimStage)
				{
				case EFeedbackAnimStage::Start:
					if (Widget->AnimStart)
						// Widget->PlayAnimation(Widget->AnimStart, 0.f, 1); //动画有点延迟，不可接受
					break;
				case EFeedbackAnimStage::Out:
					if (Widget->AnimOut)
						Widget->PlayAnimation(Widget->AnimOut, 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, true);
					break;
				default:
					break;
				}
		}
	}
}
