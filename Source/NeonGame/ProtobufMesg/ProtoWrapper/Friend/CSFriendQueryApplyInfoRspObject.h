// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/FriendApplyInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/friend.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSFriendQueryApplyInfoRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSFriendQueryApplyInfoRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSFriendQueryApplyInfoRspObject();
    virtual ~UCSFriendQueryApplyInfoRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSFriendQueryApplyInfoRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSFriendQueryApplyInfoRsp; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// ApplyInfoList start

	UFUNCTION(BlueprintCallable)
	int32 SizeApplyInfoList();

	UFUNCTION(BlueprintCallable)
	bool EmptyApplyInfoList();

	UFUNCTION(BlueprintCallable)
	UFriendApplyInfoObject* AddApplyInfoList();

	UFUNCTION(BlueprintCallable)
	void ClearApplyInfoList();

	UFUNCTION(BlueprintCallable)
	UFriendApplyInfoObject* GetApplyInfoList(int32 Index);

	// ApplyInfoList end

private:
    PBMsg::CSFriendQueryApplyInfoRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
