#pragma once
#include <google/protobuf/message.h>
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoCpp/error_code.pb.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "UObject/Object.h"
#include "NeonBasePacketHandler.generated.h"

UCLASS(Blueprintable, BlueprintType)
class NEONGAME_API UNeonBasePacketHandler : public UObject
{
	GENERATED_BODY()
public:
	virtual PBMsg::ErrorCode OnHandle(UBaseProtobufMsgObject* message)
	{
		return PBMsg::ErrorCode::NotImplementedError;
	};

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void OnASHandle(UBaseProtobufMsgObject* message);
	
};
