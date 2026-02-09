// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TaskInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/task.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CTaskListReadMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CTaskListReadMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CTaskListReadMsgObject();
    virtual ~US2CTaskListReadMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CTaskListReadMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CTaskListReadMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// TaskInfoList start

	UFUNCTION(BlueprintCallable)
	int32 SizeTaskInfoList();

	UFUNCTION(BlueprintCallable)
	bool EmptyTaskInfoList();

	UFUNCTION(BlueprintCallable)
	UTaskInfoObject* AddTaskInfoList();

	UFUNCTION(BlueprintCallable)
	void ClearTaskInfoList();

	UFUNCTION(BlueprintCallable)
	UTaskInfoObject* GetTaskInfoList(int32 Index);

	// TaskInfoList end

private:
    PBMsg::S2CTaskListReadMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
