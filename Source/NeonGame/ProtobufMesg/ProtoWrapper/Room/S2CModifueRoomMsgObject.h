// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CModifueRoomMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CModifueRoomMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CModifueRoomMsgObject();
    virtual ~US2CModifueRoomMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CModifueRoomMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CModifueRoomMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// DataType start

	UFUNCTION(BlueprintCallable)
	int32 GetDataType() const;

	UFUNCTION(BlueprintCallable)
	void SetDataType(int32 Value);

	// DataType end

	// IntValue start

	UFUNCTION(BlueprintCallable)
	int32 GetIntValue() const;

	UFUNCTION(BlueprintCallable)
	void SetIntValue(int32 Value);

	// IntValue end

	// StrValue start

	UFUNCTION(BlueprintCallable)
	FString GetStrValue() const;

	UFUNCTION(BlueprintCallable)
	void SetStrValue(const FString& Value);

	// StrValue end

private:
    PBMsg::S2CModifueRoomMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
