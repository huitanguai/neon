// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Blueprint/UserWidget.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "NeonCombatHudEP.generated.h"

class AActor;
class ALyraCharacter;
class UProgressBar;

struct FGameplayTag;
struct FNeonPlayRecoveryHudMessage;

UCLASS(Blueprintable)
class UNeonCombatHudEP : public UUserWidget
{
	GENERATED_BODY()

public:
	UNeonCombatHudEP(const FObjectInitializer& ObjectInitializer);

	virtual void NativeOnInitialized() override;

	virtual void NativeConstruct()override;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	
	virtual void NativeDestruct() override;

protected:

	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	void DelayUpdateEnergyVal();

	UFUNCTION()
	void HandleEnergyChanged(ULyraHealthComponent* HealthComponent, float OldValue, float NewValue, AActor* Instigator);
	UFUNCTION()
	void HandleEnergyCostFail(ULyraHealthComponent* HealthComponent, float CurrentEnergy, float RequiredEnergy, AActor* Instigator);

	UFUNCTION(BlueprintImplementableEvent)
	void OnEnergyChanged();

	FGameplayMessageListenerHandle MessageEventHandle;
	void OnNotifyPlayEPHud(FGameplayTag Channel, const FNeonPlayRecoveryHudMessage& Payload);

	//能量条
	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBar{ nullptr };

	// 低血量颜色
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	FLinearColor LowEPColor{ 0.854167, 0.104443, 0.003417, 0.900000 };

	// 低血量颜色
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Param")
	FLinearColor NormalEPColor{ 0.082353, 0.490196, 0.749020, 1.f };

	//低血量百分比率界线
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Param")
	float  LowEnergyPercentRate{ 0.35 };

	//UPROPERTY(BlueprintReadOnly)
	//bool IsNotTick{ false };

	//UPROPERTY(BlueprintReadOnly)
	//float TotalTime{ 0.f };

	//UPROPERTY(BlueprintReadOnly)
	//float StartPercent{ 0.f };

	//UPROPERTY(BlueprintReadOnly)
	//float EndPercent{ 0.f };
	
	UPROPERTY(Transient, BlueprintReadWrite, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> AnimError{ nullptr };
	
	UFUNCTION(BlueprintImplementableEvent)
	void ReSetWidget();

private:
	inline float GetHealDeltaValue(float DeltaTime);

	void ChangeHPColor(float Percent);

	bool IsLow{ true };
	
	// 播放动画结束回调
	UFUNCTION()
	void OnAnimErrorFinished();

	TMap<int32, TTuple<float, float, float>> EpRecord;
};
