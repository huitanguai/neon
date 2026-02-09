// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Runtime/Engine/Classes/Components/ActorComponent.h"
#include "NeonHeroUIComponent.generated.h"

USTRUCT(BlueprintType)
struct FHUDPlayerBeHurtMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 Index{0};
};

USTRUCT(BlueprintType)
struct FHUDPlayerHitFeedbackMessage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	FVector HitLocationToCauser{};

	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<AActor> DamageCauser{};
};

struct FRepDamageInfo;
class ALyraCharacter;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonHeroUIComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeonHeroUIComponent();

	UPROPERTY(EditAnywhere)
	FName HUDName = FName("WBP_HUD_PlayerBeHurt");

	UPROPERTY(EditAnywhere)
	FName HitFeedbackHUDName = FName("Hud_PlayerBehurt");

	// 受击为命中UI名字
	UPROPERTY(EditAnywhere)
	FName HitMissedHUDName = FName("NearlyBeHurt");

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY()
	TObjectPtr<ALyraCharacter> OwnerCharacter;

	UFUNCTION()
	void OnDamageReceived(const FRepDamageInfo& DamageInfo);

public:
	// 处理受击未命中UI
	void HandleHitMissedHUD(const FVector2D& Direction);
	// 根据2D方向向量判断方向
	FName GetDirectionName(const FVector2D& Direction);

	// 隐藏受击未命中UI
	void OnHiddenHitMissedHUD();
	
	UFUNCTION()
	void OnOwnerDeathStarted(AActor* OwningActor);

	UFUNCTION()
	void OnOwnerDeathFinished(AActor* OwningActor);

private:
	FTimerHandle TimerHandle_HandleMissedHUDAnimation;
};
