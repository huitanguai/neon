// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/TaskInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/task.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CTaskActivateNotifyObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CTaskActivateNotifyObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CTaskActivateNotifyObject();
    virtual ~US2CTaskActivateNotifyObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CTaskActivateNotifyObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CTaskActivateNotify; }
	
	// TaskList start

	UFUNCTION(BlueprintCallable)
	int32 SizeTaskList();

	UFUNCTION(BlueprintCallable)
	bool EmptyTaskList();

	UFUNCTION(BlueprintCallable)
	UTaskInfoObject* AddTaskList();

	UFUNCTION(BlueprintCallable)
	void ClearTaskList();

	UFUNCTION(BlueprintCallable)
	UTaskInfoObject* GetTaskList(int32 Index);

	// TaskList end

	// PlayerID start

	UFUNCTION(BlueprintCallable)
	int64 GetPlayerID() const;

	UFUNCTION(BlueprintCallable)
	void SetPlayerID(int64 Value);

	// PlayerID end

private:
    PBMsg::S2CTaskActivateNotify ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
