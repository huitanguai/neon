// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/FriendInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/friend.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSFriendQueryDataRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSFriendQueryDataRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSFriendQueryDataRspObject();
    virtual ~UCSFriendQueryDataRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSFriendQueryDataRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSFriendQueryDataRsp; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// FriendInfoList start

	UFUNCTION(BlueprintCallable)
	int32 SizeFriendInfoList();

	UFUNCTION(BlueprintCallable)
	bool EmptyFriendInfoList();

	UFUNCTION(BlueprintCallable)
	UFriendInfoObject* AddFriendInfoList();

	UFUNCTION(BlueprintCallable)
	void ClearFriendInfoList();

	UFUNCTION(BlueprintCallable)
	UFriendInfoObject* GetFriendInfoList(int32 Index);

	// FriendInfoList end

private:
    PBMsg::CSFriendQueryDataRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
