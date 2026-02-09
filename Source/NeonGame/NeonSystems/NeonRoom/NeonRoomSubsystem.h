

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "UnrealClient.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NeonSystems/NeonLogin/NeonLoginSubsystem.h"
#include "NeonGame/ScriptSystem/ScriptSystemBase.h"

#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"

#include "NeonRoomSubsystem.generated.h"

class FSubsystemCollectionBase;
class IWebSocket;
class UScriptSystemBase;
class URoomInfoObject;

UCLASS(Abstract)
class NEONGAME_API UNeonRoomSubsystem : public UScriptSystemBase
{
	GENERATED_BODY()

public:

	/*virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;W
	virtual void Deinitialize() override;*/

	//static UNeonRoomSubsystem* Get(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable)
	void SortRoomList(TArray<URoomInfoObject*>& InList);
	
};
