// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/RewardItemInfoObject.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TaskInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/task.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CTaskRewardMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CTaskRewardMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CTaskRewardMsgObject();
    virtual ~US2CTaskRewardMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CTaskRewardMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CTaskRewardMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// Task start

	UFUNCTION(BlueprintCallable)
	UTaskInfoObject* MutableTask();

	// Task end

	// RewardItemList start

	UFUNCTION(BlueprintCallable)
	int32 SizeRewardItemList();

	UFUNCTION(BlueprintCallable)
	bool EmptyRewardItemList();

	UFUNCTION(BlueprintCallable)
	URewardItemInfoObject* AddRewardItemList();

	UFUNCTION(BlueprintCallable)
	void ClearRewardItemList();

	UFUNCTION(BlueprintCallable)
	URewardItemInfoObject* GetRewardItemList(int32 Index);

	// RewardItemList end

private:
    PBMsg::S2CTaskRewardMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
