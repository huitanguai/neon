// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"

#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/inventory.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SInventoryBatchSellItemMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SInventoryBatchSellItemMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SInventoryBatchSellItemMsgObject();
    virtual ~UC2SInventoryBatchSellItemMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SInventoryBatchSellItemMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SInventoryBatchSellItemMsg; }
	
	// GridPos start

	UFUNCTION(BlueprintCallable)
	int32 SizeGridPos();

	UFUNCTION(BlueprintCallable)
	bool EmptyGridPos();

	UFUNCTION(BlueprintCallable)
	void AddGridPos(int32 Value);

	UFUNCTION(BlueprintCallable)
	void ClearGridPos();

	UFUNCTION(BlueprintCallable)
	int32 GetGridPos(const int32 Index);

	// GridPos end

private:
    PBMsg::C2SInventoryBatchSellItemMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
