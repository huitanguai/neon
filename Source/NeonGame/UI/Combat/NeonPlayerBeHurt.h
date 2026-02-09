// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "UMGExtCore/UMGExtUserWidget.h"

#include "NeonPlayerBeHurt.generated.h"

struct FHUDPlayerBeHurtMessage;
/**
 * 
 */
UCLASS()
class NEONGAME_API UNeonPlayerBeHurt : public UUMGExtUserWidget
{
	GENERATED_BODY()

public:
	UNeonPlayerBeHurt(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	UFUNCTION()
	void CameraPostProcessPlayerBeHurt(FGameplayTag Channel, const FHUDPlayerBeHurtMessage& Payload);

	void PlayAnimationForDirection(int32 DirectionIndex);

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> AnimLeft;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> AnimRight;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> AnimTop;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetAnimOptional), Transient)
	TObjectPtr<UWidgetAnimation> AnimBottom;
	
	UPROPERTY(EditAnywhere)
	float Duration = 3.f;

private:
	FGameplayMessageListenerHandle MessageListenerHandle;
};
