#pragma once

#include "CoreMinimal.h"
#include "Components/ControllerComponent.h"
#include "NeonSelectHeroComponent.generated.h"


class ALyraPlayerState;

/** 
 * 选择英雄, 切换英雄的组件, 挂载于PlayerController
 */
UCLASS(Blueprintable, meta=(BlueprintSpawnableComponent))
class NEONGAME_API UNeonSelectHeroComponent : public UControllerComponent
{
	GENERATED_BODY()

public:
	UNeonSelectHeroComponent(const FObjectInitializer& ObjectInitializer);

	/** UActorComponent */
	virtual void InitializeComponent() override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>&) const override;
	/** ~UActorComponent */


	virtual void ConfirmHero(ALyraPlayerState* LyraPlayerState, bool bIsRepick = false, bool ImmediatelyChange = false);
	virtual void ChooseHero(ALyraPlayerState* LyraPlayerState, int32 HeroID, bool bNeedQueryHerodSkin);
	virtual void ApplyHero(ALyraPlayerState* LyraPlayerState, int32 HeroID, bool bIsRePick = false, bool bIsImmediatelyChange = false);
};


