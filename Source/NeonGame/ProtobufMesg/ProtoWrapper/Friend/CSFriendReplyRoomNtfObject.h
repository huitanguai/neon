// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/AccountRoleInfoObject.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/RoomInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/friend.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSFriendReplyRoomNtfObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSFriendReplyRoomNtfObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSFriendReplyRoomNtfObject();
    virtual ~UCSFriendReplyRoomNtfObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSFriendReplyRoomNtfObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSFriendReplyRoomNtf; }
	
	// ReplierInfo start

	UFUNCTION(BlueprintCallable)
	UAccountRoleInfoObject* MutableReplierInfo();

	// ReplierInfo end

	// ReplyResult start

	UFUNCTION(BlueprintCallable)
	int32 GetReplyResult() const;

	UFUNCTION(BlueprintCallable)
	void SetReplyResult(int32 Value);

	// ReplyResult end

	// RoomInfo start

	UFUNCTION(BlueprintCallable)
	URoomInfoObject* MutableRoomInfo();

	// RoomInfo end

private:
    PBMsg::CSFriendReplyRoomNtf ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
