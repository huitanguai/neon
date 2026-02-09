// 自动生成，请勿修改！
#pragma once
#include "CoreMinimal.h"
#include "ProtobufMesg/ProtoWrapper/MsgCommon/ShopItemPurchaseParamObject.h"
#include "ProtobufMesg/BaseProtobufMsgObject.h"
#include "ProtobufMesg/ProtoWrapperCache.h"
#include "UObject/Object.h"
#include "ProtobufMesg/ProtoCpp/shop.pb.h"
#include "ProtobufMesg/ProtoCpp/msg_id.pb.h"
#include "C2SShopBatchItemPurchaseMsgObject.generated.h"

UCLASS(BlueprintType, Blueprintable)
class NEONGAME_API UC2SShopBatchItemPurchaseMsgObject : public UBaseProtobufMsgObject
{
    GENERATED_BODY()
public:
    UC2SShopBatchItemPurchaseMsgObject();
    virtual ~UC2SShopBatchItemPurchaseMsgObject() = default;
    virtual void PostInitProperties() override;
    virtual bool ParseFromTArray(const TArray<uint8>& Data, int32 Size) override;
    virtual TArray<uint8> SerializeToTArray() override;
    virtual google::protobuf::Message* GetProtobufMessage() override { return &ProtobufMessage; }
    
    UFUNCTION(BlueprintCallable)
	void CopyFrom(UC2SShopBatchItemPurchaseMsgObject* Message) { ProtobufMessage.CopyFrom(*Message->GetProtobufMessage()); }
	
	virtual uint32 GetProtobufMessageID() override { return PBMsg::MsgId::MSG_ID_C2SShopBatchItemPurchaseMsg; }
	
	// Params start

	UFUNCTION(BlueprintCallable)
	int32 SizeParams();

	UFUNCTION(BlueprintCallable)
	bool EmptyParams();

	UFUNCTION(BlueprintCallable)
	UShopItemPurchaseParamObject* AddParams();

	UFUNCTION(BlueprintCallable)
	void ClearParams();

	UFUNCTION(BlueprintCallable)
	UShopItemPurchaseParamObject* GetParams(int32 Index);

	// Params end

private:
    PBMsg::C2SShopBatchItemPurchaseMsg ProtobufMessage;

    UPROPERTY(Transient)
    TObjectPtr<UProtoWrapperCache> ObjectCache;
};
