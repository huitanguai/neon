
#pragma once

#include "CoreMinimal.h"
#include "NeonGame/ScriptSystem/ScriptSystemBase.h"

#include "Neon3DModelShowSubSystem.generated.h"

class ULevelStreaming;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOn3DModelLevelLoaded, ULevelStreaming*, StreamingLevel);

UCLASS(Abstract)
class NEONGAME_API UNeon3DModelShowSubSystem : public UScriptSystemBase
{
	GENERATED_BODY()

public:
	virtual void OnNativeInited() override;
	virtual void OnNativeDestroy() override;
	
	UFUNCTION(BlueprintCallable)
	void Create3DModelLevel(const TSoftObjectPtr<UWorld>& LevelAsset);
	
	UFUNCTION(BlueprintCallable)
	void Destroy3DModelLevel();
	
	UFUNCTION(BlueprintCallable)
	void On3DModelLevelLoaded(const TSoftObjectPtr<UWorld>& LoadedLevel);
protected:
	UPROPERTY(BlueprintAssignable)
	FOn3DModelLevelLoaded LevelLoadedEvent;
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<ULevelStreaming> StreamingLevel = nullptr;
};