// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/Define/UProtoInventoryType.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/InventoryItemInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/inventory.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SInventoryItemMoveMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SInventoryItemMoveMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SInventoryItemMoveMsgObject();
    virtual ~UC2SInventoryItemMoveMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SInventoryItemMoveMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SInventoryItemMoveMsg; }
	
	// Type start

	UFUNCTION(BlueprintCallable)
	int32 GetType();

	UFUNCTION(BlueprintCallable)
	void SetType(int32 Value);

	// Type end

	// ExchangeItemList start

	UFUNCTION(BlueprintCallable)
	int32 SizeExchangeItemList();

	UFUNCTION(BlueprintCallable)
	bool EmptyExchangeItemList();

	UFUNCTION(BlueprintCallable)
	UInventoryItemInfoObject* AddExchangeItemList();

	UFUNCTION(BlueprintCallable)
	void ClearExchangeItemList();

	UFUNCTION(BlueprintCallable)
	UInventoryItemInfoObject* GetExchangeItemList(int32 Index);

	// ExchangeItemList end

	// TargetType start

	UFUNCTION(BlueprintCallable)
	int32 GetTargetType();

	UFUNCTION(BlueprintCallable)
	void SetTargetType(int32 Value);

	// TargetType end

private:
    PBMsg::C2SInventoryItemMoveMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
