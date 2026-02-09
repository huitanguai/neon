// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Tuple.h"
#include "GameFramework/Actor.h"
#include "Engine/NavigationObjectBase.h"
#include "GameplayTagContainer.h"
//#include "NeonAISpawnableInterface.h"
//#include "NeonAISpawnFeedInterface.h"
#include "Math/UnrealMathUtility.h"
#include "Templates/SharedPointer.h"
#include "Character/NeonDamageHandlerInterface.h"
#include "NeonGame/Task/LocationActorBase.h"
#include "NeonAISpawnHiveActor.generated.h"

UCLASS(Blueprintable, BlueprintType, ClassGroup = AI)
class NEONGAME_API ANeonAISpawnHiveActor : public ALocationActorBase, public INeonDamageHandlerInterface
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TObjectPtr<USceneComponent> PrimitiveComponent;

#if WITH_EDITORONLY_DATA
private:
	UPROPERTY()
	TObjectPtr<class UArrowComponent> ArrowComponent;

	/** Returns ArrowComponent subobject **/
	class UArrowComponent* GetArrowComponent() const;
#endif //WITH_EDITORONLY_DATA

public:
	ANeonAISpawnHiveActor();

	virtual bool CanWeaponReceiveHitNotify() override
	{
		return true;
	}
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn")
	bool IsActive() const;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn")
	void SetActive(bool bActive);
	
	virtual FNeonDamageResult ReceiveDamage(const FNeonDamageContext& DamageContext) override;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Spawn")
	FNeonDamageResult K2_OnReceiveDamage(const FNeonDamageContext& DamageContext);
};
