// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/chat.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSChatFriendMsgListReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSChatFriendMsgListReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSChatFriendMsgListReqObject();
    virtual ~UCSChatFriendMsgListReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSChatFriendMsgListReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSChatFriendMsgListReq; }
	
	// friend_uid start

	UFUNCTION(BlueprintCallable)
	int64 Getfriend_uid() const;

	UFUNCTION(BlueprintCallable)
	void Setfriend_uid(int64 Value);

	// friend_uid end

private:
    PBMsg::CSChatFriendMsgListReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
