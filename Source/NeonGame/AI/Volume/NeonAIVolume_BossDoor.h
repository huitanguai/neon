#pragma once

#include "GameplayTagContainer.h"
#include "Engine/TriggerVolume.h"
#include "NeonAIVolume_BossDoor.generated.h"

class ALyraCharacter;
class ANeonAICharacter;
class ANeonAIVolume_FogDoor;
class ACharacter;

UCLASS(Blueprintable, ClassGroup = AI, DisplayName = "Boss通关门")
class NEONGAME_API ANeonAIVolume_BossDoor : public ATriggerVolume
{
	GENERATED_BODY()

	ANeonAIVolume_BossDoor();

public:

	virtual void Tick(float DeltaSeconds) override;
	
	void SetOwnerBoss(ANeonAICharacter* InBoss);
	
protected:

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	UPROPERTY(EditAnywhere)
	TObjectPtr<UStaticMeshComponent> BossDoorMeshComponent;

	UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "门平移速度")
	float OpenDoorSpeed = 150.0f;

	UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "门平移后的位置")
	FVector MoveLocation;

private:

	UFUNCTION()
	void OnBossDead(ACharacter* Character);

	void SetBossDoorActive(bool bOpenDoor);
	
	UPROPERTY(Replicated)
	bool bIsOpenDoor = false;

	UPROPERTY()
	TWeakObjectPtr<ANeonAICharacter> Boss;
	
};
