

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"

#include "google/protobuf/message.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoCpp/login.pb.h"
#include "ScriptSystem/ScriptSystemBase.h"

#include "PbHelperSubsystem.generated.h"

class FSubsystemCollectionBase;

// UE client和ds都需要用到的pb message dispatcher
UCLASS(Abstract)
class NEONGAME_API UPbHelperSubsystem : public UScriptSystemBase
{
	GENERATED_BODY()

public:
	static UPbHelperSubsystem* Get(const UObject* WorldContextObject);
	
	UFUNCTION(BlueprintImplementableEvent)
	void OnReceiveProtobufMessage(UBaseProtobufMsgObject* message, int32 PbMesgID);
};
