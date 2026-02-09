#pragma once

#include "Character/LyraCharacter.h"
#include "NeonAIBotCharacterBase.generated.h"

UCLASS()
class ANeonAIBotCharacterBase : public ALyraCharacter
{
	GENERATED_BODY()

public:
	ANeonAIBotCharacterBase(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;

	virtual void PossessedBy(AController* NewController) override;
	virtual void CharacterDead() override;
	virtual void OnDeathFinished(AActor* OwningActor) override;
	
	virtual void TickBotAnimationState();
	virtual void InitializeAbilitySystemComponent();

protected:
	void OnLyraGameExperienceLoaded(const ULyraExperienceDefinition* Experience);

	// 当Experience加载完成，此时Character才拥有对应的Controller，相关初始化流程结束
	UFUNCTION(BlueprintImplementableEvent)
	void BP_OnLyraGameExperienceLoaded(const ULyraExperienceDefinition* Experience);

private:
	uint8 bHasInitAbilitySystemComponent : 1 = false;
};
