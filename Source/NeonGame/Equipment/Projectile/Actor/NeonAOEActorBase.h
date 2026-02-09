// Base class for AOE actors that handle visuals/timing; subclasses implement effect logic.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonAOEActorBase.generated.h"

struct FBuffConfig;
class UNiagaraComponent;
class UNiagaraSystem;
class UCurveFloat;
class UUserWidget;
class UAkAudioEvent;
class UNeonIndicatorDescriptor;

USTRUCT()
struct FNeonAOEInitParamsBase
{
	GENERATED_BODY()

	UPROPERTY()
	TWeakObjectPtr<AActor> InstigatorActor;

	UPROPERTY()
	float Radius = 300.f;

	UPROPERTY()
	float TickInterval = 1.f;

	UPROPERTY()
	float DurationTime = 6.f;

	UPROPERTY()
	FLinearColor AreaColor = FLinearColor::Green;

	UPROPERTY()
	float FadeTime = 2.f;

	UPROPERTY()
	TSoftObjectPtr<UCurveFloat> FadeCurve;

	UPROPERTY()
	float FadeTick = 0.3f;

	UPROPERTY()
	TSoftObjectPtr<UAkAudioEvent> GasSound;

	UPROPERTY()
	TSoftObjectPtr<UAkAudioEvent> GasSoundEnd;
	
	UPROPERTY()
	TObjectPtr<UNiagaraSystem> NiagaraEffect = nullptr;

	UPROPERTY()
	bool bShowDebug = false;

	UPROPERTY()
	TSoftClassPtr<UUserWidget> IndicatorWidgetClass;
};

UCLASS()
class NEONGAME_API ANeonAOEActorBase : public AActor
{
	GENERATED_BODY()

public:
	ANeonAOEActorBase();

	virtual void InitAOE(const FNeonAOEInitParamsBase& InitParams);

protected:
	virtual void BeginPlay() override;

	// Per-tick effect logic implemented by subclasses.
	virtual void ApplyAOEEffect();

	virtual void OnAOEEnded() {}

	void EndAOE();
	void DestroyAOEActor();
	void FadeAOE();
	void PlayGasSound();

	void CreateIndicator();
	void DestroyIndicator();

protected:
	UPROPERTY(EditDefaultsOnly, Category="AOE")
	float Radius = 300.f;

	UPROPERTY(EditDefaultsOnly, Category="AOE")
	float TickInterval = 1.f;

	UPROPERTY(EditDefaultsOnly, Category="AOE")
	float DurationTime = 6.f;

	UPROPERTY(EditDefaultsOnly, Category="AOE")
	FLinearColor AreaColor = FLinearColor::Green;

	UPROPERTY(EditDefaultsOnly, Category="AOE|Indicator")
	TSoftClassPtr<UUserWidget> IndicatorWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category="AOE|Indicator")
	FVector2D IndicatorScreenSpaceOffset = FVector2D(0.f, -20.f);

	UPROPERTY(EditDefaultsOnly, Category="AOE|Fade")
	float FadeTime = 2.f;

	UPROPERTY(EditDefaultsOnly, Category="AOE|Fade")
	TSoftObjectPtr<UCurveFloat> FadeCurve;

	UPROPERTY(EditDefaultsOnly, Category="AOE|Fade")
	float FadeTick = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AOE|Sound")
	TSoftObjectPtr<UAkAudioEvent> StartSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AOE|Sound")
	TSoftObjectPtr<UAkAudioEvent> EndSound;

	UPROPERTY(EditDefaultsOnly, Category="AOE")
	TObjectPtr<UNiagaraSystem> NiagaraEffect;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> FXComponent = nullptr;

	bool bShowDebug = false;

	TWeakObjectPtr<AActor> InstigatorActor;

private:
	FTimerHandle TickHandle;
	FTimerHandle DestroyHandle;
	FTimerHandle FadeHandle;
	float FadeTotalTime = 0.f;
	float DelayBeforeDestroy = 0.5f;

	UPROPERTY(Transient)
	TWeakObjectPtr<UNeonIndicatorDescriptor> Indicator;
};
