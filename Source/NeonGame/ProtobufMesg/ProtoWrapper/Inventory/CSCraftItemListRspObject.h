// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/ErrorCode/UProtoErrorCode.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/inventory.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "CSCraftItemListRspObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UCSCraftItemListRspObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UCSCraftItemListRspObject();
    virtual ~UCSCraftItemListRspObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UCSCraftItemListRspObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_CSCraftItemListRsp; }
	
	// ErrorCode start

	UFUNCTION(BlueprintCallable)
	int32 GetErrorCode();

	UFUNCTION(BlueprintCallable)
	void SetErrorCode(int32 Value);

	// ErrorCode end

	// ItemCfgIDList start

	UFUNCTION(BlueprintCallable)
	int32 SizeItemCfgIDList();

	UFUNCTION(BlueprintCallable)
	bool EmptyItemCfgIDList();

	UFUNCTION(BlueprintCallable)
	void AddItemCfgIDList(int32 Value);

	UFUNCTION(BlueprintCallable)
	void ClearItemCfgIDList();

	UFUNCTION(BlueprintCallable)
	int32 GetItemCfgIDList(const int32 Index);

	// ItemCfgIDList end

private:
    PBMsg::CSCraftItemListRsp ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
