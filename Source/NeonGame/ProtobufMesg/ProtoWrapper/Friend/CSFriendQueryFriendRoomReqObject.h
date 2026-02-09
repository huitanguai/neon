// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/friend.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSFriendQueryFriendRoomReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSFriendQueryFriendRoomReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSFriendQueryFriendRoomReqObject();
    virtual ~UCSFriendQueryFriendRoomReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSFriendQueryFriendRoomReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSFriendQueryFriendRoomReq; }
	
	// PlayerUUID start

	UFUNCTION(BlueprintCallable)
	int64 GetPlayerUUID() const;

	UFUNCTION(BlueprintCallable)
	void SetPlayerUUID(int64 Value);

	// PlayerUUID end

private:
    PBMsg::CSFriendQueryFriendRoomReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
