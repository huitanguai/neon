#pragma once

#include "CoreMinimal.h"
#include "CoreUObject.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Base/Character/NeonCharacterBase.h"

#include "NeonTickSubsystem.generated.h"

// NeonTickSubsystem 针对世界Tick的子系统, 收敛一些Tick逻辑,
UCLASS(Config = Game, transient, BlueprintType, Blueprintable)
class NEONGAME_API UNeonTickSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;

	void RegisterNeonCharacter(ANeonCharacterBase* NeonCharacterPtr);
	void UnRegisterNeonCharacter(ANeonCharacterBase* NeonCharacterPtr);
	
	static UNeonTickSubsystem* Get(const UObject* WorldContextObject);

	void OnWorldPostActorTick(UWorld* World, ELevelTick TickType, float Dt);

	void OnNeonEndFrame();

	FDelegateHandle OnWorldPostActorTickDelegate;

	UPROPERTY()
	TMap<TWeakObjectPtr<ANeonCharacterBase>, TWeakObjectPtr<ANeonCharacterBase>> NeonCharacterMap;
};