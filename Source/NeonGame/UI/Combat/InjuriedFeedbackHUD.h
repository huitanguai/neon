// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/CanvasPanel.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "UMGExtCore/UMGExtUserWidget.h"
#include "InjuriedFeedbackHUD.generated.h"

class UInjuriedFeedbackItemHUD;
struct FHUDPlayerHitFeedbackMessage;
class AActor;
class ALyraCharacter;

UENUM()
enum class EFeedbackAnimStage : uint8
{
    Start,
    Out,
    None
};

struct FInjuriedFeedbackData
{
    AActor* DamageCauser = nullptr;
    
    FVector HitDirection;
    
    float ElapsedTime = 0.f;
    EFeedbackAnimStage AnimStage = EFeedbackAnimStage::Start;

    // 记录上次播放动画阶段，防止重复播放
    EFeedbackAnimStage CurrentPlayingStage = EFeedbackAnimStage::None;
};

UCLASS(Blueprintable)
class UInjuriedFeedbackHUD : public UUMGExtUserWidget
{
	GENERATED_BODY()

public:
	UInjuriedFeedbackHUD(const FObjectInitializer& ObjectInitializer);

	virtual void NativeOnInitialized() override;

	virtual void NativeConstruct()override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	virtual void NativeDestruct() override;
	
public:
	//监听消息回调
	void CameraPostProcessPlayerBeHurt(FGameplayTag Channel, const FHUDPlayerHitFeedbackMessage& Payload);
	
	// 主画布
	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	TObjectPtr<UCanvasPanel> MainPanel{ nullptr };

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UInjuriedFeedbackItemHUD> WBPFeedback_0{ nullptr };

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UInjuriedFeedbackItemHUD> WBPFeedback_1{ nullptr };

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
    TObjectPtr<UInjuriedFeedbackItemHUD> WBPFeedback_2{ nullptr };

private:
    //消息监听句柄
    FGameplayMessageListenerHandle MessageListenerHandle;

	TArray<TObjectPtr<UInjuriedFeedbackItemHUD>> FeedbackWidgets;
	TArray<FInjuriedFeedbackData> FeedbackSlots;
	
	void InitializeFeedbackWidgets();

	void AddOrUpdateFeedback(AActor* DamageCauser, const FVector& HitDirection);

	void UpdateFeedbacks(float DeltaTime);

	void RefreshUI();

	float GetAnimStageDuration(EFeedbackAnimStage Stage) const;

	// 相对摄像机角度计算
	float CalculateDamageIndicatorAngle(const FVector& Direction, const FRotator& CameraRotation) const;

	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

};
