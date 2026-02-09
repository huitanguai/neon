// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/FriendInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/friend.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSFriendChangeNtfObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSFriendChangeNtfObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSFriendChangeNtfObject();
    virtual ~UCSFriendChangeNtfObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSFriendChangeNtfObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSFriendChangeNtf; }
	
	// ChangeType start

	UFUNCTION(BlueprintCallable)
	int32 GetChangeType() const;

	UFUNCTION(BlueprintCallable)
	void SetChangeType(int32 Value);

	// ChangeType end

	// ChangeFriendInfo start

	UFUNCTION(BlueprintCallable)
	UFriendInfoObject* MutableChangeFriendInfo();

	// ChangeFriendInfo end

private:
    PBMsg::CSFriendChangeNtf ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
