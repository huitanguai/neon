// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/Define/UProtoInventoryType.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/InventoryItemInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/inventory.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "S2CInventoryItemListReadMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API US2CInventoryItemListReadMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    US2CInventoryItemListReadMsgObject();
    virtual ~US2CInventoryItemListReadMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(US2CInventoryItemListReadMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_S2CInventoryItemListReadMsg; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// InventoryItemList start

	UFUNCTION(BlueprintCallable)
	int32 SizeInventoryItemList();

	UFUNCTION(BlueprintCallable)
	bool EmptyInventoryItemList();

	UFUNCTION(BlueprintCallable)
	UInventoryItemInfoObject* AddInventoryItemList();

	UFUNCTION(BlueprintCallable)
	void ClearInventoryItemList();

	UFUNCTION(BlueprintCallable)
	UInventoryItemInfoObject* GetInventoryItemList(int32 Index);

	// InventoryItemList end

	// Type start

	UFUNCTION(BlueprintCallable)
	int32 GetType();

	UFUNCTION(BlueprintCallable)
	void SetType(int32 Value);

	// Type end

private:
    PBMsg::S2CInventoryItemListReadMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
