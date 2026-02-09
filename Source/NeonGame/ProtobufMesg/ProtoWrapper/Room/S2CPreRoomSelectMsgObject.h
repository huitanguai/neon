// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/room.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CPreRoomSelectMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CPreRoomSelectMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CPreRoomSelectMsgObject();
    virtual ~US2CPreRoomSelectMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CPreRoomSelectMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CPreRoomSelectMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// Select start

	UFUNCTION(BlueprintCallable)
	int32 GetSelect() const;

	UFUNCTION(BlueprintCallable)
	void SetSelect(int32 Value);

	// Select end

private:
    PBMsg::S2CPreRoomSelectMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
