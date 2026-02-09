#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/msg_common.pb.h"
#include "ProtobufMesg/ProtoCpp/inventory.pb.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/task.pb.h"
#include "BaseProtobufMsgObject.generated.h"

UCLASS(Blueprintable, BlueprintType, Abstract)
class NEONGAME_API UBaseProtobufMsgObject : public UObject
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable)
	virtual bool ParseFromTArray(const TArray<uint8>& data, int32 size)
	{
		UE_LOG(LogTemp, Error, TEXT("ParseFromTArray Not Implemented"));
		return false;	
	}

	UFUNCTION(BlueprintCallable)
	virtual TArray<uint8> SerializeToTArray()
	{
		UE_LOG(LogTemp, Error, TEXT("SerializeToTArray Not Implemented"));
		return TArray<uint8>();
	}

	virtual google::protobuf::Message* GetProtobufMessage()
	{
		UE_LOG(LogTemp, Error, TEXT("GetProtobufMessage Not Implemented"));
		return nullptr;
	}
	
	// 获取mesg的名称，形如:S2CXXXXMesg，开启Full时显示:PBMsg.S2CXXXXMesg
	UFUNCTION(BlueprintCallable)
	FString GetProtoMessageName(bool bFullName=false) const;
	
	UFUNCTION(BlueprintCallable)
	FString SerializeToJsonString() const;


	virtual uint32 GetProtobufMessageID() { return 0; }

};
