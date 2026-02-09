// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/Chat/UProtoEChatChannelType.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/ChatMsgDetailObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/chat.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSChatChannelMsgNtfObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSChatChannelMsgNtfObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSChatChannelMsgNtfObject();
    virtual ~UCSChatChannelMsgNtfObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSChatChannelMsgNtfObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSChatChannelMsgNtf; }
	
	// channel_type start

	UFUNCTION(BlueprintCallable)
	int32 Getchannel_type();

	UFUNCTION(BlueprintCallable)
	void Setchannel_type(int32 Value);

	// channel_type end

	// msg_list start

	UFUNCTION(BlueprintCallable)
	int32 Sizemsg_list();

	UFUNCTION(BlueprintCallable)
	bool Emptymsg_list();

	UFUNCTION(BlueprintCallable)
	UChatMsgDetailObject* Addmsg_list();

	UFUNCTION(BlueprintCallable)
	void Clearmsg_list();

	UFUNCTION(BlueprintCallable)
	UChatMsgDetailObject* Getmsg_list(int32 Index);

	// msg_list end

	// friend_uid start

	UFUNCTION(BlueprintCallable)
	int64 Getfriend_uid() const;

	UFUNCTION(BlueprintCallable)
	void Setfriend_uid(int64 Value);

	// friend_uid end

private:
    PBMsg::CSChatChannelMsgNtf ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
