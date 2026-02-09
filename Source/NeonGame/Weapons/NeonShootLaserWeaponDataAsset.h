// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonShootWeaponDataAsset.h"
#include "NeonShootLaserWeaponDataAsset.generated.h"

/**
 * 激光射击武器DA
 */
UCLASS()
class UNeonShootLaserWeaponDataAsset : public UNeonShootWeaponDataAsset
{
	GENERATED_BODY()

public:
	//持续表演激光特效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Laser|Effect")
	TObjectPtr<UFXSystemAsset> ContinueLaserFX;

	//表演激光特效挂载偏移
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Laser|Effect")
	FVector ContinueLaserFXOffset = FVector::ZeroVector;

	//3P位置上传频率
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Laser|Effect")
	float ContinueLaserFXLocationUploadFor3PInterval = 0.03f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Laser|Effect")
	float ContinueLaserReleaseDelayTime = 2.0f;
	
	//持续激光音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Laser|Sound")
	TObjectPtr<UAkAudioEvent> ContinueLaserSoundEvent = nullptr;
	
	//最后一发的激光音效
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Laser|Sound")
	TObjectPtr<UAkAudioEvent> ContinueLaserFinalShootSoundEvent = nullptr;
};
