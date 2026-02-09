// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/chat.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSChatSetWorldChannelReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSChatSetWorldChannelReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSChatSetWorldChannelReqObject();
    virtual ~UCSChatSetWorldChannelReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSChatSetWorldChannelReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSChatSetWorldChannelReq; }
	
	// open start

	UFUNCTION(BlueprintCallable)
	int32 Getopen() const;

	UFUNCTION(BlueprintCallable)
	void Setopen(int32 Value);

	// open end

private:
    PBMsg::CSChatSetWorldChannelReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
