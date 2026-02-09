

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "UnrealClient.h"
#include "NeonGame/ScriptSystem/ScriptSystemBase.h"

#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"

#include "GameServerCheatSubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogGSCheat, Log, All);
//extern TAutoConsoleVariable<FString> CVarAddCoin;

UCLASS()
class NEONGAME_API UGameServerCheatSubsystem : public UScriptSystemBase
{
	GENERATED_BODY()

	virtual void OnNativeInited() override;

protected:
	UFUNCTION(BlueprintImplementableEvent)
	void InitCmd2Comment();

	UFUNCTION(BlueprintImplementableEvent)
	void GameServerCheat(const FString& Cmd, const TArray< FString >& InArgs);

protected:
	UPROPERTY(BlueprintReadWrite)
	TMap<FString, FString>  Cmd2Comment;
};

