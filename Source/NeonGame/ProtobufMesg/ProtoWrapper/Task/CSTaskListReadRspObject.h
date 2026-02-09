// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TaskGroupInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/task.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSTaskListReadRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSTaskListReadRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSTaskListReadRspObject();
    virtual ~UCSTaskListReadRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSTaskListReadRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSTaskListReadRsp; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// task_list start

	UFUNCTION(BlueprintCallable)
	int32 Sizetask_list();

	UFUNCTION(BlueprintCallable)
	bool Emptytask_list();

	UFUNCTION(BlueprintCallable)
	UTaskGroupInfoObject* Addtask_list();

	UFUNCTION(BlueprintCallable)
	void Cleartask_list();

	UFUNCTION(BlueprintCallable)
	UTaskGroupInfoObject* Gettask_list(int32 Index);

	// task_list end

private:
    PBMsg::CSTaskListReadRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
