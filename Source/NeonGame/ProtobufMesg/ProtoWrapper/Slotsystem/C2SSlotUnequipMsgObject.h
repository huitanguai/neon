// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/SlotSystem.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SSlotUnequipMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SSlotUnequipMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SSlotUnequipMsgObject();
    virtual ~UC2SSlotUnequipMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SSlotUnequipMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SSlotUnequipMsg; }
	
	// SlotType start

	UFUNCTION(BlueprintCallable)
	int32 GetSlotType() const;

	UFUNCTION(BlueprintCallable)
	void SetSlotType(int32 Value);

	// SlotType end

	// Count start

	UFUNCTION(BlueprintCallable)
	int32 GetCount() const;

	UFUNCTION(BlueprintCallable)
	void SetCount(int32 Value);

	// Count end

private:
    PBMsg::C2SSlotUnequipMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
