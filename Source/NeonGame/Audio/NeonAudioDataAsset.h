#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AkAudioEvent.h"
#include "NeonAudioDataAsset.generated.h"

UCLASS(BlueprintType)
class NEONGAME_API UNeonAudioDataAsset : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Male Audio")
	TSoftObjectPtr<UAkAudioEvent> MaleFootstepEvent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Female Audio")
	TSoftObjectPtr<UAkAudioEvent> FemaleFootstepEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Male Audio")
	TSoftObjectPtr<UAkAudioEvent> MaleJumpEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Female Audio")
	TSoftObjectPtr<UAkAudioEvent> FemaleJumpEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Male Audio")
	TSoftObjectPtr<UAkAudioEvent> MaleLandEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Female Audio")
	TSoftObjectPtr<UAkAudioEvent> FemaleLandEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Male Audio")
	TSoftObjectPtr<UAkAudioEvent> MaleDeathEvent;

	UPROPERTY(EditDefaultsOnly, Category = "Female Audio")
	TSoftObjectPtr<UAkAudioEvent> FemaleDeathEvent;
};