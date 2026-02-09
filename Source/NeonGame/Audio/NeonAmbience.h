#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonAmbience.generated.h"

class UAkRtpc;
class UBoxComponent;
class UAkComponent;
class APawn;

UCLASS(meta = (PrioritizeCategories = "Config"))
class NEONGAME_API ANeonAmbience : public AActor
{
	GENERATED_BODY()

public:
	ANeonAmbience();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<USceneComponent> DefaultSceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ZoneBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAkComponent> Ak;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	bool bDebugBoxInEditor = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	bool bDebugSoundInEditor = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	TObjectPtr<APawn> PlayerRef;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	float UpdateInterval = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	int32 UpdateRange = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	TObjectPtr<UAkRtpc> RTPC;

private:
	bool IsPlayerInsideZone() const;
	bool IsPlayerInsideUpdateRange() const;
	bool bInsideZone;
	float TimeSinceLastUpdate = 0.0f;

};

