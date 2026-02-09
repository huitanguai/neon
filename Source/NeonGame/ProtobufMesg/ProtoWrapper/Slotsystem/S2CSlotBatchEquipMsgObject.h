// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/SlotItemInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/SlotSystem.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CSlotBatchEquipMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CSlotBatchEquipMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CSlotBatchEquipMsgObject();
    virtual ~US2CSlotBatchEquipMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CSlotBatchEquipMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CSlotBatchEquipMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// SuccessList start

	UFUNCTION(BlueprintCallable)
	int32 SizeSuccessList();

	UFUNCTION(BlueprintCallable)
	bool EmptySuccessList();

	UFUNCTION(BlueprintCallable)
	USlotItemInfoObject* AddSuccessList();

	UFUNCTION(BlueprintCallable)
	void ClearSuccessList();

	UFUNCTION(BlueprintCallable)
	USlotItemInfoObject* GetSuccessList(int32 Index);

	// SuccessList end

	// FailureList start

	UFUNCTION(BlueprintCallable)
	int32 SizeFailureList();

	UFUNCTION(BlueprintCallable)
	bool EmptyFailureList();

	UFUNCTION(BlueprintCallable)
	USlotItemInfoObject* AddFailureList();

	UFUNCTION(BlueprintCallable)
	void ClearFailureList();

	UFUNCTION(BlueprintCallable)
	USlotItemInfoObject* GetFailureList(int32 Index);

	// FailureList end

private:
    PBMsg::S2CSlotBatchEquipMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
