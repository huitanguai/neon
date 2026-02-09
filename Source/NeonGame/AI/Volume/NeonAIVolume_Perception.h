#pragma once

#include "GameplayTagContainer.h"
#include "Engine/TriggerVolume.h"
#include "NeonAIVolume_Perception.generated.h"

class ANeonAIVolume_BossArea;
class ALyraCharacter;
class ANeonAICharacter;
class ANeonAIVolume_FogDoor;
class ANeonAIVolume_BossDoor;

UCLASS(Blueprintable, ClassGroup = AI, DisplayName = "感知Volume")
class NEONGAME_API ANeonAIVolume_Perception : public ATriggerVolume
{
	GENERATED_BODY()

	ANeonAIVolume_Perception();

	virtual void BeginPlay() override;
	
protected:

	UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "作用范围 True为Volume内， false 整个场景")
	bool InVolumeOrWorld = true;
	
	UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "所属怪物的AiTag")
	FGameplayTag OwnerAiTag;

	UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "该Perception所属房雾门")
	TArray<TObjectPtr<ANeonAIVolume_FogDoor>> FogDoors;

	UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "该Perception所属BossDoor")
	TArray<TObjectPtr<ANeonAIVolume_BossDoor>> BossDoors;

	UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "该Perception所属战斗区域")
	TArray<TObjectPtr<ANeonAIVolume_BossArea>> BossArea;
	
	UFUNCTION()
	void OnOverlapBegin(AActor* OverlappedActor, AActor* OtherActor);

	UFUNCTION()
	void OnOverlapEnd(AActor* OverlappedActor, AActor* OtherActor);

private:

	static void AddPotentialTarget(ANeonAICharacter* Monster, ALyraCharacter* TargetHero);
	
	//Volume 所属AiCharacter
	UPROPERTY()
	TSet<TObjectPtr<ANeonAICharacter>> OwnerAiCharacters;

	UPROPERTY()
	TSet<TObjectPtr<ALyraCharacter>> OverlapHeroes;
};
