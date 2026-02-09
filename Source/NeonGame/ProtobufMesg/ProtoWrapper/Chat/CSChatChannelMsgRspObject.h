// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/Chat/UProtoEChatChannelType.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/chat.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSChatChannelMsgRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSChatChannelMsgRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSChatChannelMsgRspObject();
    virtual ~UCSChatChannelMsgRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSChatChannelMsgRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSChatChannelMsgRsp; }
	
	// error_code start

	UFUNCTION(BlueprintCallable)
	int32 Geterror_code() const;

	UFUNCTION(BlueprintCallable)
	void Seterror_code(int32 Value);

	// error_code end

	// channel_type start

	UFUNCTION(BlueprintCallable)
	int32 Getchannel_type();

	UFUNCTION(BlueprintCallable)
	void Setchannel_type(int32 Value);

	// channel_type end

	// cd start

	UFUNCTION(BlueprintCallable)
	int32 Getcd() const;

	UFUNCTION(BlueprintCallable)
	void Setcd(int32 Value);

	// cd end

	// friend_uid start

	UFUNCTION(BlueprintCallable)
	int64 Getfriend_uid() const;

	UFUNCTION(BlueprintCallable)
	void Setfriend_uid(int64 Value);

	// friend_uid end

private:
    PBMsg::CSChatChannelMsgRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
