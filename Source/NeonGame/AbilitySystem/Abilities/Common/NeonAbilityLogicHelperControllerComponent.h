// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/LyraCharacter.h"
#include "Components/ControllerComponent.h"
#include "Player/LyraPlayerController.h"
#include "NeonAbilityLogicHelperControllerComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonAbilityLogicHelperControllerComponent : public UControllerComponent
{
	GENERATED_BODY()

public:
	UNeonAbilityLogicHelperControllerComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	static UNeonAbilityLogicHelperControllerComponent* FindNeonAbilityLogicHelperControllerComponent(AActor* Actor)
	{
		if (Actor->IsValidLowLevel())
		{
			const ALyraCharacter* LyraCharacter = Cast<ALyraCharacter>(Actor);
			if (LyraCharacter->IsValidLowLevel())
			{
				const ALyraPlayerController* LyraPlayerController = LyraCharacter->GetLyraPlayerController();
				return IsValid(LyraPlayerController) ? Cast<UNeonAbilityLogicHelperControllerComponent>(LyraPlayerController->GetComponentByClass(StaticClass())) : nullptr;
			}
		}
		return nullptr;
	}

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void InitializeComponent() override;

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION(BlueprintImplementableEvent, meta=(DisplayName="OnPossessedPawnChanged"))
	void K2_OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

#pragma region ChargeAbility
	UFUNCTION(BlueprintImplementableEvent)
	void BroadcastChargeCountChange(FGameplayTag ChargeChangedMessageTag, const int32 NewCount);

	UFUNCTION(BlueprintImplementableEvent)
	void BroadcastRechargeDuration(FGameplayTag RechargeDurationMessageTag, const float Duration, const float ElapsedTime);
#pragma endregion 
};
