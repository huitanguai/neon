// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/RewardItemInfoObject.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TaskGroupInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/task.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSTaskRewardRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSTaskRewardRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSTaskRewardRspObject();
    virtual ~UCSTaskRewardRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSTaskRewardRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSTaskRewardRsp; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// task start

	UFUNCTION(BlueprintCallable)
	UTaskGroupInfoObject* Mutabletask();

	// task end

	// reward_list start

	UFUNCTION(BlueprintCallable)
	int32 Sizereward_list();

	UFUNCTION(BlueprintCallable)
	bool Emptyreward_list();

	UFUNCTION(BlueprintCallable)
	URewardItemInfoObject* Addreward_list();

	UFUNCTION(BlueprintCallable)
	void Clearreward_list();

	UFUNCTION(BlueprintCallable)
	URewardItemInfoObject* Getreward_list(int32 Index);

	// reward_list end

private:
    PBMsg::CSTaskRewardRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
