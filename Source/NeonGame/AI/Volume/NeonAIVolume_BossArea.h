#pragma once

#include "GameplayTagContainer.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "Engine/TriggerVolume.h"
#include "NeonAIVolume_BossArea.generated.h"

struct FLyraVerbMessage;
class ANeonRestartSpawnVolume;
class ALyraCharacter;
class ANeonAICharacter;
class ALyraPlayerController;
class AActor;

UCLASS(Blueprintable, ClassGroup = AI, DisplayName = "Boss房Volume")
class NEONGAME_API ANeonAIVolume_BossArea : public ATriggerVolume
{
	GENERATED_BODY()

	ANeonAIVolume_BossArea();

public:

	UFUNCTION(BlueprintCallable)
	bool GetRandomPointInVolumeByLocation(FVector& RandPoint, FVector Origin, float CharacterRadius, float HalfHeight);

	UFUNCTION(BlueprintCallable)
	FVector GetRandomRespawnPointAfterTeamWipe();

	UFUNCTION(BlueprintCallable)
	bool GetIsTeamWipe();

	void SetOwnerBoss(ANeonAICharacter* InBoss);
	
protected:

	UPROPERTY(EditAnywhere, Category="Config", DisplayName = "单方向找点间隔距离")
	int32 FindIntervalDist = 200;

	UPROPERTY(EditAnywhere, Category="Config", DisplayName = "单方向找点最大次数")
	int32 FindMaxNum = 5;
	
	UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "能从Volume中心点位置 向上向下找到地面Floor的允许高度")
	float FindFloorHeight = 3000.0f;
	
	UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "专属于地面Floor的ObjectTypeQuery")
	TEnumAsByte<EObjectTypeQuery> FloorObjectType;

	UPROPERTY(EditAnywhere, Category = "Config", DisplayName = "团灭后的特殊复活点")
	TArray<TObjectPtr<ANeonRestartSpawnVolume>> TeamWipeRespawnLocations;

private:
	UPROPERTY()
	TArray<TObjectPtr<ALyraPlayerController>> PlayersInVolume;

	bool bIsTeamWipe = false;
	bool bBossFightStart = false;

	FGameplayMessageListenerHandle DeathStartEventHandle;
	FGameplayMessageListenerHandle RespawnCompleteEventHandle;

	UPROPERTY()
	TWeakObjectPtr<ANeonAICharacter> Boss;
private:

	void CheckPointInVolume(TArray<FVector>& FindPoints, const FVector& Location) const;

	bool CheckPointIsInVolume(const FVector& Location) const;

	UFUNCTION()
	void OnBossBehaviorTagChange(ANeonAIController* AIController, FGameplayTag LastBehavior, FGameplayTag NewBehavior);
	UFUNCTION()
	void OnBossDead(ACharacter* Character);
	
	UFUNCTION()
	void HandlePlayerDeathStart(FGameplayTag Channel, const FLyraVerbMessage& Payload);
	UFUNCTION()
	void HandlePlayerRespawnComplete(FGameplayTag Channel, const FLyraVerbMessage& Payload);

	void CheckIfTeamWipe();
	void OnTeamWipe();
	
	virtual void BeginPlay() override;
	
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;
};


