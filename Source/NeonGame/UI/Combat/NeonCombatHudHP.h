// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once


#include "Blueprint/UserWidget.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "NeonCombatHudHP.generated.h"

class AActor;
class ALyraCharacter;
class UProgressBar;
class USlider;
class ULyraHealthComponent;

struct FGameplayTag;
struct FNeonPlayRecoveryHudMessage;
struct FLinearColor;

UCLASS(Blueprintable)
class UNeonCombatHudHP : public UUserWidget
{
	GENERATED_BODY()

public:
	UNeonCombatHudHP(const FObjectInitializer& ObjectInitializer);

	virtual void NativeOnInitialized() override;

	virtual void NativeConstruct()override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	virtual void NativeDestruct() override;

protected:
	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	void DelayUpdateHealthVal();

	UFUNCTION()
	void HandleHealthChanged(ULyraHealthComponent* HealthComponent, float OldValue, float NewValue, AActor* Instigator);

	UFUNCTION(BlueprintImplementableEvent)
	void OnHealthChanged();

	FGameplayMessageListenerHandle MessageEventHandle;
	void OnNotifyPlayHPHud(FGameplayTag Channel, const FNeonPlayRecoveryHudMessage& Payload );

protected:
	//血量过渡条
	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBar{ nullptr };

	//血量条
	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBarFill{ nullptr };

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<USlider> SliderBarFillIcon{ nullptr };

	// 低血量颜色
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	FLinearColor LowHPColor{1.0f, 0.0f, 0.0f, 1.f};

	// 血量减少平滑过渡速度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Param")
	float SmoothProgressSpeed{ 0.f };

	//低血量百分比率界线
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Param")
	float  LowHPPercentRate{ 0.5f };

private:

	inline float GetHealDeltaValue(float DeltaTime);

	void ChangeHPColor(float Percent);

	TMap<int32, TTuple<float, float, float>> HealRecord;

	FLinearColor NormalHPColor;

	bool IsLow{ false };
};
