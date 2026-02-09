// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/chat.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSChatFriendMsgReadReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSChatFriendMsgReadReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSChatFriendMsgReadReqObject();
    virtual ~UCSChatFriendMsgReadReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSChatFriendMsgReadReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSChatFriendMsgReadReq; }
	
	// friend_uid start

	UFUNCTION(BlueprintCallable)
	int64 Getfriend_uid() const;

	UFUNCTION(BlueprintCallable)
	void Setfriend_uid(int64 Value);

	// friend_uid end

	// max_id start

	UFUNCTION(BlueprintCallable)
	int32 Getmax_id() const;

	UFUNCTION(BlueprintCallable)
	void Setmax_id(int32 Value);

	// max_id end

private:
    PBMsg::CSChatFriendMsgReadReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
