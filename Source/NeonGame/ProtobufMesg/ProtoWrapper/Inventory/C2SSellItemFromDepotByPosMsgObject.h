// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/inventory.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SSellItemFromDepotByPosMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SSellItemFromDepotByPosMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SSellItemFromDepotByPosMsgObject();
    virtual ~UC2SSellItemFromDepotByPosMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SSellItemFromDepotByPosMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SSellItemFromDepotByPosMsg; }
	
	// GridPos start

	UFUNCTION(BlueprintCallable)
	int32 GetGridPos() const;

	UFUNCTION(BlueprintCallable)
	void SetGridPos(int32 Value);

	// GridPos end

	// Count start

	UFUNCTION(BlueprintCallable)
	int32 GetCount() const;

	UFUNCTION(BlueprintCallable)
	void SetCount(int32 Value);

	// Count end

private:
    PBMsg::C2SSellItemFromDepotByPosMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
