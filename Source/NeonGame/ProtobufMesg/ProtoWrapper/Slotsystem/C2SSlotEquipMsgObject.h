// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/SlotSystem.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SSlotEquipMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SSlotEquipMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SSlotEquipMsgObject();
    virtual ~UC2SSlotEquipMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SSlotEquipMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SSlotEquipMsg; }
	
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

	// CfgID start

	UFUNCTION(BlueprintCallable)
	int32 GetCfgID() const;

	UFUNCTION(BlueprintCallable)
	void SetCfgID(int32 Value);

	// CfgID end

	// InstanceID start

	UFUNCTION(BlueprintCallable)
	int64 GetInstanceID() const;

	UFUNCTION(BlueprintCallable)
	void SetInstanceID(int64 Value);

	// InstanceID end

private:
    PBMsg::C2SSlotEquipMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
