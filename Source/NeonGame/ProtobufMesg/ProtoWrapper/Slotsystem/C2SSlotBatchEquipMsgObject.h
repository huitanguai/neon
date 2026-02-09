// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/SlotItemInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/SlotSystem.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SSlotBatchEquipMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SSlotBatchEquipMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SSlotBatchEquipMsgObject();
    virtual ~UC2SSlotBatchEquipMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SSlotBatchEquipMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SSlotBatchEquipMsg; }
	
	// SlotItemList start

	UFUNCTION(BlueprintCallable)
	int32 SizeSlotItemList();

	UFUNCTION(BlueprintCallable)
	bool EmptySlotItemList();

	UFUNCTION(BlueprintCallable)
	USlotItemInfoObject* AddSlotItemList();

	UFUNCTION(BlueprintCallable)
	void ClearSlotItemList();

	UFUNCTION(BlueprintCallable)
	USlotItemInfoObject* GetSlotItemList(int32 Index);

	// SlotItemList end

private:
    PBMsg::C2SSlotBatchEquipMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
