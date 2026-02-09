// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/InventoryItemInfoObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/inventory.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSRecycleItemReqObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSRecycleItemReqObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSRecycleItemReqObject();
    virtual ~UCSRecycleItemReqObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSRecycleItemReqObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSRecycleItemReq; }
	
	// ItemList start

	UFUNCTION(BlueprintCallable)
	int32 SizeItemList();

	UFUNCTION(BlueprintCallable)
	bool EmptyItemList();

	UFUNCTION(BlueprintCallable)
	UInventoryItemInfoObject* AddItemList();

	UFUNCTION(BlueprintCallable)
	void ClearItemList();

	UFUNCTION(BlueprintCallable)
	UInventoryItemInfoObject* GetItemList(int32 Index);

	// ItemList end

private:
    PBMsg::CSRecycleItemReq ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
