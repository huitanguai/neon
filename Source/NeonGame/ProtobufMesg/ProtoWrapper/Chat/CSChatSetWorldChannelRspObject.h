// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/chat.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSChatSetWorldChannelRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSChatSetWorldChannelRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSChatSetWorldChannelRspObject();
    virtual ~UCSChatSetWorldChannelRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSChatSetWorldChannelRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSChatSetWorldChannelRsp; }
	
	// error_code start

	UFUNCTION(BlueprintCallable)
	int32 Geterror_code() const;

	UFUNCTION(BlueprintCallable)
	void Seterror_code(int32 Value);

	// error_code end

private:
    PBMsg::CSChatSetWorldChannelRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
