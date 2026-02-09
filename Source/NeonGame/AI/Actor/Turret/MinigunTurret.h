// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NeonAIBaseTurret.h"
#include "AbilitySystem/Abilities/Passive/NeonGameplayAbility_P_TurretSparePart.h"
#include "GameplayAbilities/Public/GameplayEffectTypes.h"
#include "MinigunTurret.generated.h"

class UGameplayEffect;


UCLASS()
class NEONGAME_API AMinigunTurret : public ANeonAIBaseTurret
{
	GENERATED_BODY()

public:
	AMinigunTurret();

public:
	//最大射程
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="TurretConfig")
	TSubclassOf<UGameplayEffect> DamageGE;

	//伤害
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="TurretConfig")
	float BaseDamage = 70.f;

	//炮台零件伤害增幅
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="TurretConfig")
	TArray<FSparePartLevelItem> SparePartBoost;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, meta = (Categories = "SetByCaller"), Category="TurretConfig")
	FGameplayTag DamageDataTag;;

private:
	UPROPERTY()
	TArray<TObjectPtr<AActor>> DamageIgnore;

	UPROPERTY()
	float BoostMultiplier = 1.f;

protected:
	void OnTurretSparePartChanged(const FOnAttributeChangeData& ChangeData);

public:
	virtual void BeginPlay() override;
	virtual void StartOpenFire_Implementation(AActor* TargetActor, USceneComponent* TargetComp) override;
	virtual void OpenFireLoop_Implementation() override;
};
