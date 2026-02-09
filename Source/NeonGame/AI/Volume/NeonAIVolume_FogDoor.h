#pragma once

#include "GameplayTagContainer.h"
#include "Engine/TriggerVolume.h"
#include "NeonAIVolume_FogDoor.generated.h"

class UArrowComponent;
class ANeonAICharacter;
class UNiagaraComponent;
class ANeonAIController;
class ALyraCharacter;
class ACharacter;
class UBoxComponent;

UCLASS(Blueprintable, ClassGroup = AI, DisplayName = "房雾门")
class NEONGAME_API ANeonAIVolume_FogDoor : public ATriggerVolume
{
	GENERATED_BODY()

	ANeonAIVolume_FogDoor();

public:

	virtual void BeginPlay() override;
	
	void SetOwnerBoss(ANeonAICharacter* InBoss);

protected:

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UNiagaraComponent> NiagaraComponent = nullptr; 

	//房雾门内检测体积
	UPROPERTY(EditAnywhere, DisplayName = "房内检测体积")
	TObjectPtr<UBoxComponent> InsideBrushComponent = nullptr;
	
	//防雾门外检测体积
	UPROPERTY(EditAnywhere, DisplayName = "房外检测体积")
	TObjectPtr<UBoxComponent> OutsideBrushComponent = nullptr;

	//玩家的碰撞通道
	UPROPERTY(EditAnywhere)
	TEnumAsByte<ECollisionChannel> PlayerCollisionChannel = ECC_Pawn;
	
private:

	UFUNCTION()
	void OnInsideComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOutsideComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnBossBehaviorTagChange(ANeonAIController* AIController, FGameplayTag LastBehavior, FGameplayTag NewBehavior);

	UFUNCTION()
	void OnBossDead(ACharacter* Character);
	
	void SetFogDoorActive(bool bActive);

	void CheckFogDoorOverlap();
	
	UPROPERTY(ReplicatedUsing = OnRep_ActiveFogDoor)
	bool bActiveFogDoor = false;

	UFUNCTION()
	void OnRep_ActiveFogDoor();
	
	UPROPERTY()
	TWeakObjectPtr<ANeonAICharacter> Boss;
	
};

