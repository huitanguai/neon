// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/Chat/UProtoEChatChannelType.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/chat.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSChatChannelMsgReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSChatChannelMsgReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSChatChannelMsgReqObject();
    virtual ~UCSChatChannelMsgReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSChatChannelMsgReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSChatChannelMsgReq; }
	
	// channel_type start

	UFUNCTION(BlueprintCallable)
	int32 Getchannel_type();

	UFUNCTION(BlueprintCallable)
	void Setchannel_type(int32 Value);

	// channel_type end

	// text start

	UFUNCTION(BlueprintCallable)
	FString Gettext() const;

	UFUNCTION(BlueprintCallable)
	void Settext(const FString& Value);

	// text end

	// friend_uid start

	UFUNCTION(BlueprintCallable)
	int64 Getfriend_uid() const;

	UFUNCTION(BlueprintCallable)
	void Setfriend_uid(int64 Value);

	// friend_uid end

private:
    PBMsg::CSChatChannelMsgReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
