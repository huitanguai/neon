

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "UnrealClient.h"
#include "NeonGame/ScriptSystem/ScriptSystemBase.h"
#include "NeonInteractDeviceSubsystem.generated.h"

class ALyraPlayerController;

UCLASS(Abstract)
class NEONGAME_API UNeonInteractDeviceSubsystem : public UScriptSystemBase
{
	GENERATED_BODY()
protected:
	virtual void OnNativeInited() override;
	
public:
	static UNeonInteractDeviceSubsystem* Get(const UObject* WorldContextObject);

	/* 服务器上有玩家退出处理 */
	/*UFUNCTION(BlueprintImplementableEvent)
	void OnPlayerQuitMatchHandle_Server(ALyraPlayerController* InPlayerController, int32 Reason);*/

	UFUNCTION(BlueprintImplementableEvent)
	void OnPlayerOfflineChange(int64 InPlayerUID, bool InIsOffline);
	
	/* 玩家回调 */
	void OnPlayerBeginPlayHandle_Server(ALyraPlayerController* InPlayerController);
	void OnPlayerEndPlayHandle_Server(ALyraPlayerController* InPlayerController);
	
	UFUNCTION(BlueprintImplementableEvent)
	void OnPlayerNetCleanupHandle_Server(AActor* PlayerController);
	UFUNCTION(BlueprintImplementableEvent)
	void OnPlayerReloginHandle_Server(AActor* PlayerController);
};
